/* mspinel_mbedtls.h on ESP-IDF.

   ESP-IDF v6 carries Mbed TLS 4, where PSA Crypto replaces the old
   primitives (mbedtls_sha256_*, mbedtls_aes_*, mbedtls_gcm_*). A PSA
   multipart operation cannot outlive the C call that starts it here: ESP's
   PSA drivers malloc their contexts, which nothing would free with the Ruby
   object. So the primitives are the peripherals' own: SHA through
   sha/sha_core.h, AES and GCM through aes/esp_aes.h and aes/esp_aes_gcm.h,
   whose contexts are plain structs (GCM keeps the IV and AAD pointers only
   for the call that hands them over).

   Ruby keeps a key as its PEM. Each call parses it, does its work and frees
   the context; a generated key is made with PSA, copied out and destroyed
   in the same call. */
#include <stdbool.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include "aes/esp_aes.h"
#include "aes/esp_aes_gcm.h"
#include "sha/sha_core.h"
#include "mbedtls/error.h"
#include "mbedtls/md.h"
#include "mbedtls/pk.h"
#include "mbedtls/platform_util.h"
#include "psa/crypto.h"
#include "mspinel_err.h"
#include "mspinel_mbedtls.h"

/* beside Mbed TLS's and PSA's errors */
#define ERR_KEY_TYPE (-0x10001) /* not the kind of key asked for */
#define ERR_NO_MEM   (-0x10002)

/* err as the contract answers it; a count passes */
static int result(int err) {
  char text[128];
  if (err >= 0) return err;
  if (err == ERR_KEY_TYPE) return mspinel_fail(-1, "key type mismatch");
  if (err == ERR_NO_MEM) return mspinel_fail(-1, "out of memory");
  mbedtls_strerror(err, text, sizeof text);
  return mspinel_fail(-1, "%s", text);
}

/* ---- the peripherals ---- */

/* The SHA peripheral is shared, so each call takes it, loads the state the
   call before left, runs the blocks and reads the state again. */
void mspinel_sha_blocks(int alg, uint32_t state[8], int first, const unsigned char *in, size_t blocks) {
  esp_sha_type type = alg == MSPINEL_SHA1 ? SHA1 : SHA2_256;
  esp_sha_acquire_hardware();
  esp_sha_set_mode(type);
  if (!first) esp_sha_write_digest_state(type, state);
  for (size_t i = 0; i < blocks; i++) esp_sha_block(type, in + i * 64, first && i == 0);
  esp_sha_read_digest_state(type, state);
  esp_sha_release_hardware();
}

typedef union {
  esp_aes_context aes;
  esp_gcm_context gcm;
} aes_t;

int mspinel_aes_size(void) { return sizeof(aes_t); }

int mspinel_aes_start(void *aes, const unsigned char *key, size_t n) {
  esp_aes_init(aes);
  return result(esp_aes_setkey(aes, key, n * 8));
}

int mspinel_aes_block(void *aes, int encrypt, const unsigned char *in, unsigned char *out) {
  return result(esp_aes_crypt_ecb(aes, encrypt ? ESP_AES_ENCRYPT : ESP_AES_DECRYPT, in, out));
}

int mspinel_gcm_start(void *aes, const unsigned char *key, size_t n) {
  esp_aes_gcm_init(aes);
  /* the cipher argument is not read: it is AES only */
  return result(esp_aes_gcm_setkey(aes, 0, key, n * 8));
}

int mspinel_gcm_set_iv(void *aes, int encrypt, const unsigned char *iv, size_t n) {
  return result(esp_aes_gcm_starts(aes, encrypt ? ESP_AES_ENCRYPT : ESP_AES_DECRYPT, iv, n));
}

int mspinel_gcm_update_ad(void *aes, const unsigned char *ad, size_t n) {
  return result(esp_aes_gcm_update_ad(aes, ad, n));
}

int mspinel_gcm_update(void *aes, const unsigned char *in, size_t n, unsigned char *out) {
  size_t len;
  return result(esp_aes_gcm_update(aes, in, n, out, n, &len));
}

int mspinel_gcm_finish(void *aes, unsigned char tag[16]) {
  size_t len;
  return result(esp_aes_gcm_finish(aes, NULL, 0, &len, tag, 16));
}

/* ---- public keys: RSA and EC ---- */

int mspinel_pk_signature_max(void) { return MBEDTLS_PK_SIGNATURE_MAX_SIZE; }

/* the key in pem (PEM or DER); private tells which kind it is */
static int load(mbedtls_pk_context *pk, const char *pem, size_t n, bool *private) {
  /* Mbed TLS takes PEM with its terminating NUL counted */
  unsigned char *buf = malloc(n + 1);
  if (!buf) return ERR_NO_MEM;
  memcpy(buf, pem, n);
  buf[n] = '\0';
  size_t len = strstr((const char *)buf, "-----BEGIN") ? n + 1 : n;
  int err = mbedtls_pk_parse_public_key(pk, buf, len);
  *private = false;
  if (err) {
    mbedtls_pk_free(pk);
    mbedtls_pk_init(pk);
    err = mbedtls_pk_parse_key(pk, buf, len, NULL, 0);
    *private = err == 0;
  }
  mbedtls_platform_zeroize(buf, n + 1);
  free(buf);
  return err;
}

static int pk_type(mbedtls_pk_context *pk) {
  psa_key_type_t t = mbedtls_pk_get_key_type(pk);
  if (PSA_KEY_TYPE_IS_RSA(t)) return MSPINEL_PK_RSA;
  if (PSA_KEY_TYPE_IS_ECC(t)) return MSPINEL_PK_EC;
  return 0;
}

/* The key as PEM: the private key when it has one. Its armor says which
   (Mbed TLS writes "-----BEGIN RSA PRIVATE KEY-----", "-----BEGIN EC
   PRIVATE KEY-----" or "-----BEGIN PUBLIC KEY-----"), which is how
   mbedtls.rb tells. */
static int pk_pem(mbedtls_pk_context *pk, bool private, unsigned char *out, size_t cap) {
  int err = private ? mbedtls_pk_write_key_pem(pk, out, cap) : mbedtls_pk_write_pubkey_pem(pk, out, cap);
  return err ? err : (int)strlen((const char *)out);
}

int mspinel_pk_parse(const char *pem, size_t n, int kind, void *out, size_t cap) {
  mbedtls_pk_context pk;
  bool private;
  mbedtls_pk_init(&pk);
  int err = load(&pk, pem, n, &private);
  if (!err && pk_type(&pk) != kind) err = ERR_KEY_TYPE;
  if (!err) err = pk_pem(&pk, private, out, cap);
  mbedtls_pk_free(&pk);
  return result(err);
}

int mspinel_pk_public(const char *pem, size_t n, void *out, size_t cap) {
  mbedtls_pk_context pk;
  bool private;
  mbedtls_pk_init(&pk);
  int err = load(&pk, pem, n, &private);
  if (!err) err = pk_pem(&pk, false, out, cap);
  mbedtls_pk_free(&pk);
  return result(err);
}

/* a key PSA generates with attr, answered as PEM; the PSA key is gone after */
static int pk_generate(psa_key_attributes_t *attr, const uint8_t *exponent, size_t exponent_len, unsigned char *out,
                       size_t cap) {
  mbedtls_svc_key_id_t id;
  psa_set_key_usage_flags(attr, PSA_KEY_USAGE_EXPORT);
  psa_status_t st;
  if (exponent_len) {
    psa_custom_key_parameters_t custom = { 0 };
    st = psa_generate_key_custom(attr, &custom, exponent, exponent_len, &id);
  } else {
    st = psa_generate_key(attr, &id);
  }
  psa_reset_key_attributes(attr);
  if (st != PSA_SUCCESS) return result(st);
  mbedtls_pk_context pk;
  mbedtls_pk_init(&pk);
  int err = mbedtls_pk_copy_from_psa(id, &pk);
  psa_destroy_key(id);
  if (!err) err = pk_pem(&pk, true, out, cap);
  mbedtls_pk_free(&pk);
  return result(err);
}

int mspinel_pk_generate_rsa(int bits, int exponent, void *out, size_t cap) {
  psa_key_attributes_t attr = PSA_KEY_ATTRIBUTES_INIT;
  uint8_t e[4];
  size_t e_len = 0;
  if (exponent != 65537) {
    /* the public exponent, big-endian with no leading zeros */
    for (int shift = 24; shift >= 0; shift -= 8)
      if (e_len || (exponent >> shift) & 0xff) e[e_len++] = (uint8_t)(exponent >> shift);
    if (!e_len) return mspinel_fail(-1, "invalid length");
  }
  psa_set_key_type(&attr, PSA_KEY_TYPE_RSA_KEY_PAIR);
  psa_set_key_bits(&attr, bits);
  return pk_generate(&attr, e, e_len, out, cap);
}

/* the curves Mbed TLS named, as PSA's family and size */
static const struct {
  const char *name;
  psa_ecc_family_t family;
  size_t bits;
} curves[] = {
  { "secp256r1", PSA_ECC_FAMILY_SECP_R1, 256 },
  { "secp384r1", PSA_ECC_FAMILY_SECP_R1, 384 },
  { "secp521r1", PSA_ECC_FAMILY_SECP_R1, 521 },
  { "secp256k1", PSA_ECC_FAMILY_SECP_K1, 256 },
  { "brainpoolP256r1", PSA_ECC_FAMILY_BRAINPOOL_P_R1, 256 },
  { "brainpoolP384r1", PSA_ECC_FAMILY_BRAINPOOL_P_R1, 384 },
  { "brainpoolP512r1", PSA_ECC_FAMILY_BRAINPOOL_P_R1, 512 },
};

int mspinel_pk_generate_ec(const char *curve, void *out, size_t cap) {
  for (size_t i = 0; i < sizeof curves / sizeof curves[0]; i++) {
    if (strcmp(curve, curves[i].name) != 0) continue;
    psa_key_attributes_t attr = PSA_KEY_ATTRIBUTES_INIT;
    psa_set_key_type(&attr, PSA_KEY_TYPE_ECC_KEY_PAIR(curves[i].family));
    psa_set_key_bits(&attr, curves[i].bits);
    return pk_generate(&attr, NULL, 0, out, cap);
  }
  return mspinel_fail(-1, "invalid curve name");
}

static mbedtls_md_type_t md_of(int alg) { return alg == MSPINEL_SHA1 ? MBEDTLS_MD_SHA1 : MBEDTLS_MD_SHA256; }

int mspinel_pk_sign_hash(const char *pem, size_t n, int alg, const unsigned char *hash, size_t hash_len, void *out,
                         size_t cap) {
  mbedtls_pk_context pk;
  bool private;
  size_t len = 0;
  mbedtls_pk_init(&pk);
  int err = load(&pk, pem, n, &private);
  if (!err && !private) err = ERR_KEY_TYPE;
  if (!err) err = mbedtls_pk_sign(&pk, md_of(alg), hash, hash_len, out, cap, &len);
  mbedtls_pk_free(&pk);
  return err ? result(err) : (int)len;
}

int mspinel_pk_verify_hash(const char *pem, size_t n, int alg, const char *sig, size_t sn, const unsigned char *hash,
                           size_t hash_len) {
  mbedtls_pk_context pk;
  bool private;
  mbedtls_pk_init(&pk);
  int err = load(&pk, pem, n, &private);
  if (!err) err = mbedtls_pk_verify(&pk, md_of(alg), hash, hash_len, (const unsigned char *)sig, sn) == 0 ? 1 : 0;
  mbedtls_pk_free(&pk);
  return result(err);
}
