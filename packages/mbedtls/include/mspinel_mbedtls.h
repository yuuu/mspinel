/* The contract of the mbedtls package. mbedtls.rb binds the first part, all
   of it in mbedtls.c for every port but the keys, which each port
   (ports/<sdk>/mbedtls.c) has with the primitives of the second.

   Contexts are memory Ruby owns (an IO::Buffer of the size a call answers),
   so they may hold no other: nothing would free it. A call that makes bytes
   writes them to out, cap bytes long, and answers their count. One that
   fails answers below 0 and leaves its reason in mspinel_reason()
   (mspinel_err.h). Nothing is kept between calls but in that memory, so
   every program that calls at once has its own. */
#ifndef MSPINEL_MBEDTLS_H
#define MSPINEL_MBEDTLS_H
#include <stddef.h>
#include <stdint.h>

/* the digests */
#define MSPINEL_SHA1   1
#define MSPINEL_SHA256 2

/* the cipher modes */
#define MSPINEL_CBC 1
#define MSPINEL_GCM 2

/* the kinds of key */
#define MSPINEL_PK_RSA 1
#define MSPINEL_PK_EC  2

/* the room a key's PEM takes at most */
#define MSPINEL_PEM_MAX 8192

/* ---- digests ---- */

int mspinel_digest_size(void);
int mspinel_digest_start(void *ctx, int alg);
int mspinel_digest_update(void *ctx, const char *in, size_t n);
int mspinel_digest_finish(void *ctx, void *out, size_t cap);

/* ---- HMAC-SHA256 (RFC 2104) ---- */

int mspinel_hmac_size(void);
int mspinel_hmac_start(void *ctx, const char *key, size_t n);
/* starts over with the same key */
int mspinel_hmac_reset(void *ctx);
int mspinel_hmac_update(void *ctx, const char *in, size_t n);
int mspinel_hmac_finish(void *ctx, void *out, size_t cap);

/* ---- AES-CMAC with a 128-bit key (RFC 4493) ---- */

int mspinel_cmac_size(void);
int mspinel_cmac_start(void *ctx, const char *key, size_t n);
int mspinel_cmac_reset(void *ctx);
int mspinel_cmac_update(void *ctx, const char *in, size_t n);
/* also starts over, as Mbed TLS's cmac_finish does */
int mspinel_cmac_finish(void *ctx, void *out, size_t cap);

/* ---- AES-CBC (PKCS#7 padding) and AES-GCM ---- */

int mspinel_cipher_size(void);
int mspinel_cipher_start(void *ctx, int mode, int key_len);
int mspinel_cipher_set_op(void *ctx, int encrypt);
int mspinel_cipher_set_key(void *ctx, const char *key, size_t n);
int mspinel_cipher_set_iv(void *ctx, const char *iv, size_t n);
/* GCM's associated data, all of it, before any other */
int mspinel_cipher_update_ad(void *ctx, const char *ad, size_t n);
/* Writes up to n + 16 bytes. Only whole blocks come out: the rest is held
   back for the next call, or for finish. */
int mspinel_cipher_update(void *ctx, const char *in, size_t n, void *out, size_t cap);
int mspinel_cipher_finish(void *ctx, void *out, size_t cap);
/* GCM's tag after finish; nothing for CBC */
int mspinel_cipher_tag(void *ctx, void *out, size_t cap);
/* 1 when the tag is the one computed at finish (or for CBC), 0 when not */
int mspinel_cipher_check_tag(void *ctx, const char *tag, size_t n);

/* ---- public keys: signatures ---- */

/* the signature of data's alg hash */
int mspinel_pk_sign(const char *pem, size_t n, int alg, const char *data, size_t dn, void *out, size_t cap);
/* 1 when sig signs data's alg hash, 0 when it does not */
int mspinel_pk_verify(const char *pem, size_t n, int alg, const char *sig, size_t sn, const char *data, size_t dn);

/* ---- each port: public keys ---- */

/* the most bytes a signature takes */
int mspinel_pk_signature_max(void);
/* The PEM of the key in pem (PEM or DER), private when it is a private key;
   its armor tells which. kind: MSPINEL_PK_RSA or _EC, what it must be. */
int mspinel_pk_parse(const char *pem, size_t n, int kind, void *out, size_t cap);
/* the PEM of its public key */
int mspinel_pk_public(const char *pem, size_t n, void *out, size_t cap);
/* the PEM of a new private key */
int mspinel_pk_generate_rsa(int bits, int exponent, void *out, size_t cap);
int mspinel_pk_generate_ec(const char *curve, void *out, size_t cap);
int mspinel_pk_sign_hash(const char *pem, size_t n, int alg, const unsigned char *hash, size_t hash_len, void *out,
                         size_t cap);
int mspinel_pk_verify_hash(const char *pem, size_t n, int alg, const char *sig, size_t sn, const unsigned char *hash,
                           size_t hash_len);

/* ---- each port: the primitives mbedtls.c builds on ---- */

/* Runs whole 64-byte blocks through alg. state holds the digest's bytes so
   far; first: it holds nothing yet, and starts from alg's initial value. */
void mspinel_sha_blocks(int alg, uint32_t state[8], int first, const unsigned char *in, size_t blocks);

/* An AES key's context, for blocks or for GCM: plain memory, aligned to 8 */
int mspinel_aes_size(void);
int mspinel_aes_start(void *aes, const unsigned char *key, size_t n);
/* one 16-byte block; in and out may be the same */
int mspinel_aes_block(void *aes, int encrypt, const unsigned char *in, unsigned char *out);

int mspinel_gcm_start(void *aes, const unsigned char *key, size_t n);
int mspinel_gcm_set_iv(void *aes, int encrypt, const unsigned char *iv, size_t n);
/* Called once, before any data, with all of it. */
int mspinel_gcm_update_ad(void *aes, const unsigned char *ad, size_t n);
/* n bytes to n bytes: whole blocks, but for the last call before finish
   (ESP-IDF starts every call at a new block, whatever the last one left) */
int mspinel_gcm_update(void *aes, const unsigned char *in, size_t n, unsigned char *out);
int mspinel_gcm_finish(void *aes, unsigned char tag[16]);

#endif
