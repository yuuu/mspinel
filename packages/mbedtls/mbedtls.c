/* mspinel_mbedtls.h: what is built on a hash's block, AES's block and a
   key's signature, which is the same on every port. */
#include <stdalign.h>
#include <stdbool.h>
#include <stdint.h>
#include <string.h>
#include "mspinel_err.h"
#include "mspinel_mbedtls.h"

static int out_of_order(void) { return mspinel_fail(-1, "called out of order"); }
static int bad_length(void) { return mspinel_fail(-1, "invalid length"); }
static int bad_decrypt(void) { return mspinel_fail(-1, "bad decrypt"); }
static int too_small(void) { return mspinel_fail(-1, "output buffer too small"); }

/* memset the compiler may not leave out */
static void wipe(void *p, size_t n) {
  for (volatile unsigned char *b = p; n > 0; n--) *b++ = 0;
}

/* ---- SHA-1 and SHA-256, a block at a time ---- */

typedef struct {
  int alg;
  bool started;          /* a block has been run */
  uint64_t total;        /* bytes taken */
  uint32_t state[8];     /* the digest's bytes so far */
  unsigned char buf[64]; /* input short of a block */
} sha_t;

static size_t sha_len(const sha_t *s) { return s->alg == MSPINEL_SHA1 ? 20 : 32; }

static void sha_start(sha_t *s, int alg) {
  memset(s, 0, sizeof *s);
  s->alg = alg;
}

static void sha_blocks(sha_t *s, const unsigned char *in, size_t blocks) {
  mspinel_sha_blocks(s->alg, s->state, !s->started, in, blocks);
  s->started = true;
}

static void sha_update(sha_t *s, const void *data, size_t n) {
  const unsigned char *in = data;
  size_t left = (size_t)(s->total & 63);
  s->total += n;
  if (left) {
    size_t take = 64 - left < n ? 64 - left : n;
    memcpy(s->buf + left, in, take);
    in += take;
    n -= take;
    if (left + take < 64) return;
    sha_blocks(s, s->buf, 1);
  }
  if (n >= 64) sha_blocks(s, in, n / 64);
  memcpy(s->buf, in + n / 64 * 64, n % 64);
}

/* the digest into dst; s is spent */
static void sha_finish(sha_t *s, unsigned char *dst) {
  unsigned char pad[72] = { 0x80 };
  uint64_t bits = s->total * 8;
  size_t left = (size_t)(s->total & 63);
  size_t padn = left < 56 ? 56 - left : 120 - left;
  for (int i = 0; i < 8; i++) pad[padn + i] = (unsigned char)(bits >> (56 - 8 * i));
  sha_update(s, pad, padn + 8);
  memcpy(dst, s->state, sha_len(s));
  wipe(s->buf, sizeof s->buf);
}

static int check_alg(int alg) {
  return alg == MSPINEL_SHA1 || alg == MSPINEL_SHA256 ? 0 : mspinel_fail(-1, "unsupported digest");
}

/* ---- digests ---- */

typedef struct {
  sha_t sha;
  bool finished;
} digest_t;

int mspinel_digest_size(void) { return sizeof(digest_t); }

int mspinel_digest_start(void *ctx, int alg) {
  digest_t *d = ctx;
  if (check_alg(alg) != 0) return -1;
  memset(d, 0, sizeof *d);
  sha_start(&d->sha, alg);
  return 0;
}

int mspinel_digest_update(void *ctx, const char *in, size_t n) {
  digest_t *d = ctx;
  if (d->finished) return out_of_order();
  sha_update(&d->sha, in, n);
  return 0;
}

int mspinel_digest_finish(void *ctx, void *out, size_t cap) {
  digest_t *d = ctx;
  if (d->finished) return out_of_order();
  if (cap < sha_len(&d->sha)) return too_small();
  d->finished = true;
  sha_finish(&d->sha, out);
  return (int)sha_len(&d->sha);
}

/* the length of data's hash, written to hash */
static size_t hash_of(int alg, const void *data, size_t n, unsigned char hash[32]) {
  sha_t s;
  sha_start(&s, alg);
  sha_update(&s, data, n);
  sha_finish(&s, hash);
  return sha_len(&s);
}

/* ---- HMAC-SHA256 ---- */

typedef struct {
  sha_t inner;
  unsigned char k0[64];
  bool finished;
} hmac_t;

int mspinel_hmac_size(void) { return sizeof(hmac_t); }

/* starts s with the key's block, xored with pad */
static void hmac_pad(sha_t *s, const unsigned char *k0, unsigned char pad) {
  unsigned char block[64];
  for (int i = 0; i < 64; i++) block[i] = k0[i] ^ pad;
  sha_start(s, MSPINEL_SHA256);
  sha_update(s, block, 64);
  wipe(block, sizeof block);
}

int mspinel_hmac_reset(void *ctx) {
  hmac_t *h = ctx;
  h->finished = false;
  hmac_pad(&h->inner, h->k0, 0x36);
  return 0;
}

int mspinel_hmac_start(void *ctx, const char *key, size_t n) {
  hmac_t *h = ctx;
  memset(h, 0, sizeof *h);
  if (n > 64) hash_of(MSPINEL_SHA256, key, n, h->k0);
  else memcpy(h->k0, key, n);
  return mspinel_hmac_reset(h);
}

int mspinel_hmac_update(void *ctx, const char *in, size_t n) {
  hmac_t *h = ctx;
  if (h->finished) return out_of_order();
  sha_update(&h->inner, in, n);
  return 0;
}

int mspinel_hmac_finish(void *ctx, void *out, size_t cap) {
  hmac_t *h = ctx;
  unsigned char ih[32];
  sha_t outer;
  if (h->finished) return out_of_order();
  if (cap < 32) return too_small();
  h->finished = true;
  sha_finish(&h->inner, ih);
  hmac_pad(&outer, h->k0, 0x5c);
  sha_update(&outer, ih, 32);
  sha_finish(&outer, out);
  wipe(ih, sizeof ih);
  return 32;
}

/* ---- AES-CMAC ---- */

typedef struct {
  unsigned char k1[16], k2[16];
  unsigned char x[16]; /* the chain so far */
  unsigned char m[16]; /* the last block, held back for the subkey */
  size_t m_len;
  alignas(8) unsigned char aes[]; /* the port's */
} cmac_t;

int mspinel_cmac_size(void) { return (int)sizeof(cmac_t) + mspinel_aes_size(); }

static void dbl(unsigned char *dst, const unsigned char *src) {
  unsigned char carry = 0;
  for (int i = 15; i >= 0; i--) {
    unsigned char b = src[i];
    dst[i] = (unsigned char)(b << 1) | carry;
    carry = b >> 7;
  }
  if (src[0] & 0x80) dst[15] ^= 0x87;
}

int mspinel_cmac_reset(void *ctx) {
  cmac_t *c = ctx;
  memset(c->x, 0, 16);
  c->m_len = 0;
  return 0;
}

int mspinel_cmac_start(void *ctx, const char *key, size_t n) {
  cmac_t *c = ctx;
  unsigned char l[16] = { 0 };
  if (n != 16) return bad_length();
  memset(c, 0, sizeof *c);
  int err = mspinel_aes_start(c->aes, (const unsigned char *)key, n);
  if (err == 0) err = mspinel_aes_block(c->aes, 1, l, l);
  if (err != 0) return err;
  dbl(c->k1, l);
  dbl(c->k2, c->k1);
  wipe(l, sizeof l);
  return 0;
}

static int cmac_chain(cmac_t *c, const unsigned char *block) {
  for (int i = 0; i < 16; i++) c->x[i] ^= block[i];
  return mspinel_aes_block(c->aes, 1, c->x, c->x);
}

int mspinel_cmac_update(void *ctx, const char *in, size_t n) {
  cmac_t *c = ctx;
  while (n > 0) {
    if (c->m_len == 16) {
      int err = cmac_chain(c, c->m);
      if (err != 0) return err;
      c->m_len = 0;
    }
    size_t take = 16 - c->m_len < n ? 16 - c->m_len : n;
    memcpy(c->m + c->m_len, in, take);
    c->m_len += take;
    in += take;
    n -= take;
  }
  return 0;
}

int mspinel_cmac_finish(void *ctx, void *out, size_t cap) {
  cmac_t *c = ctx;
  unsigned char last[16] = { 0 };
  if (cap < 16) return too_small();
  memcpy(last, c->m, c->m_len);
  if (c->m_len < 16) last[c->m_len] = 0x80;
  for (int i = 0; i < 16; i++) last[i] ^= c->m_len == 16 ? c->k1[i] : c->k2[i];
  int err = cmac_chain(c, last);
  if (err == 0) memcpy(out, c->x, 16);
  mspinel_cmac_reset(c);
  return err != 0 ? err : 16;
}

/* ---- AES-CBC and AES-GCM ---- */

typedef struct {
  int mode;
  int op; /* 1 to encrypt, 0 to decrypt, or -1 before either */
  size_t key_len, iv_len;
  bool key_set, iv_set, started, ad_set, finished;
  unsigned char iv[16];  /* CBC: the block before */
  unsigned char buf[16]; /* input short of a block, or the block CBC holds back */
  size_t buf_len;
  unsigned char tag[16];          /* GCM: after finish */
  alignas(8) unsigned char aes[]; /* the port's */
} cipher_t;

int mspinel_cipher_size(void) { return (int)sizeof(cipher_t) + mspinel_aes_size(); }

int mspinel_cipher_start(void *ctx, int mode, int key_len) {
  cipher_t *c = ctx;
  memset(c, 0, sizeof *c);
  c->mode = mode;
  c->op = -1;
  c->key_len = (size_t)key_len;
  c->iv_len = mode == MSPINEL_CBC ? 16 : 12;
  return 0;
}

int mspinel_cipher_set_op(void *ctx, int encrypt) {
  cipher_t *c = ctx;
  if (c->key_set) return out_of_order();
  c->op = encrypt ? 1 : 0;
  return 0;
}

int mspinel_cipher_set_key(void *ctx, const char *key, size_t n) {
  cipher_t *c = ctx;
  const unsigned char *k = (const unsigned char *)key;
  if (c->op < 0 || c->key_set) return out_of_order();
  if (n != c->key_len) return bad_length();
  int err = c->mode == MSPINEL_CBC ? mspinel_aes_start(c->aes, k, n) : mspinel_gcm_start(c->aes, k, n);
  if (err == 0) c->key_set = true;
  return err;
}

int mspinel_cipher_set_iv(void *ctx, const char *iv, size_t n) {
  cipher_t *c = ctx;
  if (c->op < 0 || c->iv_set) return out_of_order();
  if (n != c->iv_len) return bad_length();
  memcpy(c->iv, iv, n);
  c->iv_set = true;
  return 0;
}

/* Ready for data? GCM starts at the first, so the key and the IV may come
   in either order. */
static int ready(cipher_t *c) {
  if (!c->key_set || !c->iv_set || c->finished) return out_of_order();
  if (c->mode == MSPINEL_CBC || c->started) return 0;
  int err = mspinel_gcm_set_iv(c->aes, c->op, c->iv, c->iv_len);
  if (err == 0) c->started = true;
  return err;
}

int mspinel_cipher_update_ad(void *ctx, const char *ad, size_t n) {
  cipher_t *c = ctx;
  if (c->mode != MSPINEL_GCM) return out_of_order();
  if (c->ad_set) return mspinel_fail(-1, "the associated data comes in one piece, before the rest");
  int err = ready(c);
  if (err != 0 || n == 0) return err;
  c->ad_set = true;
  return mspinel_gcm_update_ad(c->aes, (const unsigned char *)ad, n);
}

/* whole blocks to out, the rest to buf */
static int gcm_update(cipher_t *c, const unsigned char *in, size_t n, unsigned char *out) {
  size_t produced = 0;
  int err = 0;
  c->ad_set = true; /* too late for any */
  if (c->buf_len > 0) {
    size_t take = 16 - c->buf_len < n ? 16 - c->buf_len : n;
    memcpy(c->buf + c->buf_len, in, take);
    c->buf_len += take;
    in += take;
    n -= take;
    if (c->buf_len < 16) return 0;
    err = mspinel_gcm_update(c->aes, c->buf, 16, out);
    c->buf_len = 0;
    produced = 16;
  }
  size_t whole = n & ~(size_t)15;
  if (err == 0 && whole > 0) err = mspinel_gcm_update(c->aes, in, whole, out + produced);
  if (err != 0) return err;
  memcpy(c->buf, in + whole, n - whole);
  c->buf_len = n - whole;
  return (int)(produced + whole);
}

/* the block held back, to out */
static int cbc_block(cipher_t *c, unsigned char *out) {
  int err;
  if (c->op) {
    for (int i = 0; i < 16; i++) c->iv[i] ^= c->buf[i];
    err = mspinel_aes_block(c->aes, 1, c->iv, c->iv);
    memcpy(out, c->iv, 16);
  } else {
    err = mspinel_aes_block(c->aes, 0, c->buf, out);
    for (int i = 0; i < 16; i++) out[i] ^= c->iv[i];
    memcpy(c->iv, c->buf, 16);
  }
  c->buf_len = 0;
  return err;
}

int mspinel_cipher_update(void *ctx, const char *in, size_t n, void *out, size_t cap) {
  cipher_t *c = ctx;
  unsigned char *dst = out;
  if (cap < n + 16) return too_small();
  int err = ready(c);
  if (err != 0) return err;
  if (c->mode == MSPINEL_GCM) return gcm_update(c, (const unsigned char *)in, n, dst);
  int produced = 0;
  while (n > 0) {
    size_t take = 16 - c->buf_len < n ? 16 - c->buf_len : n;
    memcpy(c->buf + c->buf_len, in, take);
    c->buf_len += take;
    in += take;
    n -= take;
    /* decryption keeps the last block for finish, which strips its padding */
    if (c->buf_len < 16 || (!c->op && n == 0)) break;
    if ((err = cbc_block(c, dst + produced)) != 0) return err;
    produced += 16;
  }
  return produced;
}

int mspinel_cipher_finish(void *ctx, void *out, size_t cap) {
  cipher_t *c = ctx;
  unsigned char *dst = out;
  if (cap < 16) return too_small();
  int err = ready(c);
  if (err != 0) return err;
  c->finished = true;
  if (c->mode == MSPINEL_GCM) {
    if (c->buf_len > 0) err = mspinel_gcm_update(c->aes, c->buf, c->buf_len, dst);
    if (err == 0) err = mspinel_gcm_finish(c->aes, c->tag);
    return err != 0 ? err : (int)c->buf_len;
  }
  if (c->op) {
    size_t pad = 16 - c->buf_len;
    memset(c->buf + c->buf_len, (int)pad, pad);
    err = cbc_block(c, dst);
    return err != 0 ? err : 16;
  }
  if (c->buf_len != 16) return bad_decrypt();
  if ((err = cbc_block(c, dst)) != 0) return err;
  unsigned char pad = dst[15];
  if (pad == 0 || pad > 16) return bad_decrypt();
  for (int i = 16 - pad; i < 16; i++)
    if (dst[i] != pad) return bad_decrypt();
  return 16 - pad;
}

int mspinel_cipher_tag(void *ctx, void *out, size_t cap) {
  cipher_t *c = ctx;
  if (c->mode != MSPINEL_GCM) return 0;
  if (!c->finished) return out_of_order();
  if (cap < 16) return too_small();
  memcpy(out, c->tag, 16);
  return 16;
}

int mspinel_cipher_check_tag(void *ctx, const char *tag, size_t n) {
  cipher_t *c = ctx;
  if (c->mode != MSPINEL_GCM) return 1;
  if (!c->finished) return out_of_order();
  if (n < 4 || n > 16) return bad_length();
  volatile unsigned char diff = 0; /* every byte, whichever differs */
  for (size_t i = 0; i < n; i++) diff |= c->tag[i] ^ (unsigned char)tag[i];
  return diff == 0;
}

/* ---- signatures ---- */

int mspinel_pk_sign(const char *pem, size_t n, int alg, const char *data, size_t dn, void *out, size_t cap) {
  unsigned char hash[32];
  if (check_alg(alg) != 0) return -1;
  if (cap < (size_t)mspinel_pk_signature_max()) return too_small();
  size_t len = hash_of(alg, data, dn, hash);
  return mspinel_pk_sign_hash(pem, n, alg, hash, len, out, cap);
}

int mspinel_pk_verify(const char *pem, size_t n, int alg, const char *sig, size_t sn, const char *data, size_t dn) {
  unsigned char hash[32];
  if (check_alg(alg) != 0) return -1;
  size_t len = hash_of(alg, data, dn, hash);
  return mspinel_pk_verify_hash(pem, n, alg, sig, sn, hash, len);
}
