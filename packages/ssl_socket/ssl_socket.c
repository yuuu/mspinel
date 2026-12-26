/* mspinel_ssl_socket.h on Mbed TLS 4: the sessions. Nothing is kept between calls but in the session's memory,
   so every program that calls at once has its own.

   The records go through the socket's descriptor with send and recv; a
   descriptor in non-blocking mode (Spinel's sockets can be) is waited on
   with select. */
#include <errno.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/select.h>
#include <sys/socket.h>
#include <time.h>
#include "mbedtls/error.h"
#include "mbedtls/net_sockets.h"
#include "mbedtls/pk.h"
#include "mbedtls/platform_util.h"
#include "mbedtls/ssl.h"
#include "mbedtls/x509_crt.h"
#include "mspinel_err.h"
#include "mspinel_ssl_socket.h"

/* beside Mbed TLS's errors */
#define ERR_TIMEOUT (-0x10001)
#define ERR_NO_MEM  (-0x10002)

typedef struct {
  bool open; /* between a handshake and close: the contexts hold memory */
  int fd;
  int64_t deadline; /* of the call under way, in us; 0 for none */
  mbedtls_ssl_context ssl;
  mbedtls_ssl_config conf;
  mbedtls_x509_crt ca, own;
  mbedtls_pk_context key;
} session_t;

int mspinel_ssl_size(void) { return sizeof(session_t); }

static int64_t now_us(void) {
  struct timespec ts;
  clock_gettime(CLOCK_MONOTONIC, &ts);
  return (int64_t)ts.tv_sec * 1000000 + ts.tv_nsec / 1000;
}

/* err as the contract answers it; more is what else there is to say */
static int fail(int err, const char *what, const char *more) {
  char text[128];
  if (err == ERR_TIMEOUT) return mspinel_fail(MSPINEL_SSL_TIMED_OUT, "%s: timed out", what);
  if (err == ERR_NO_MEM) snprintf(text, sizeof text, "out of memory");
  else mbedtls_strerror(err, text, sizeof text);
  return mspinel_fail(-1, "%s: %s%s", what, text, more);
}

static int closed(const char *what) { return mspinel_fail(-1, "%s: closed", what); }

/* ---- the descriptor ---- */

/* until fd is ready (write or read) or the call's deadline */
static int wait_fd(session_t *s, bool write) {
  fd_set set;
  struct timeval tv, *tvp = NULL;
  FD_ZERO(&set);
  FD_SET(s->fd, &set);
  if (s->deadline) {
    int64_t left = s->deadline - now_us();
    if (left <= 0) return ERR_TIMEOUT;
    tv.tv_sec = left / 1000000;
    tv.tv_usec = left % 1000000;
    tvp = &tv;
  }
  int rc = select(s->fd + 1, write ? NULL : &set, write ? &set : NULL, NULL, tvp);
  if (rc == 0) return ERR_TIMEOUT;
  return rc < 0 ? MBEDTLS_ERR_NET_POLL_FAILED : 0;
}

static int bio_error(void) {
  if (errno == EAGAIN || errno == EWOULDBLOCK || errno == EINTR) return 1;
  if (errno == EPIPE || errno == ECONNRESET) return MBEDTLS_ERR_NET_CONN_RESET;
  return 0;
}

/* A blocking descriptor would sit in send or recv past the deadline, so
   with one the descriptor is waited on first. */
static int bio_send(void *p, const unsigned char *buf, size_t n) {
  session_t *s = p;
  for (;;) {
    int rc;
    if (s->deadline && (rc = wait_fd(s, true)) != 0) return rc;
    rc = send(s->fd, buf, n, 0);
    if (rc >= 0) return rc;
    int e = bio_error();
    if (e < 0) return e;
    if (e == 0) return MBEDTLS_ERR_NET_SEND_FAILED;
    if (!s->deadline && (rc = wait_fd(s, true)) != 0) return rc;
  }
}

static int bio_recv(void *p, unsigned char *buf, size_t n) {
  session_t *s = p;
  for (;;) {
    int rc;
    if (s->deadline && (rc = wait_fd(s, false)) != 0) return rc;
    rc = recv(s->fd, buf, n, 0);
    if (rc >= 0) return rc;
    int e = bio_error();
    if (e < 0) return e;
    if (e == 0) return MBEDTLS_ERR_NET_RECV_FAILED;
    if (!s->deadline && (rc = wait_fd(s, false)) != 0) return rc;
  }
}

static void set_deadline(session_t *s, int timeout_ms) {
  s->deadline = timeout_ms < 0 ? 0 : now_us() + (int64_t)timeout_ms * 1000;
}

/* ---- sessions ---- */

/* What Mbed TLS holds for s; s itself is the caller's memory */
static void session_free(session_t *s) {
  mbedtls_ssl_free(&s->ssl);
  mbedtls_ssl_config_free(&s->conf);
  mbedtls_x509_crt_free(&s->ca);
  mbedtls_x509_crt_free(&s->own);
  mbedtls_pk_free(&s->key);
  s->open = false;
}

/* PEM as Mbed TLS takes it: with its terminating NUL counted */
static int parse_crt(mbedtls_x509_crt *crt, const char *pem, size_t n) {
  unsigned char *buf = malloc(n + 1);
  if (!buf) return ERR_NO_MEM;
  memcpy(buf, pem, n);
  buf[n] = '\0';
  int rc = mbedtls_x509_crt_parse(crt, buf, strstr((char *)buf, "-----BEGIN") ? n + 1 : n);
  free(buf);
  return rc < 0 ? rc : 0;
}

static int parse_key(mbedtls_pk_context *key, const char *pem, size_t n) {
  unsigned char *buf = malloc(n + 1);
  if (!buf) return ERR_NO_MEM;
  memcpy(buf, pem, n);
  buf[n] = '\0';
  int rc = mbedtls_pk_parse_key(key, buf, strstr((char *)buf, "-----BEGIN") ? n + 1 : n, NULL, 0);
  mbedtls_platform_zeroize(buf, n + 1);
  free(buf);
  return rc;
}

/* why the server's certificate was refused, " (...)", or "" when it was not */
static const char *verdict(session_t *s, char *text, size_t cap) {
  uint32_t flags = mbedtls_ssl_get_verify_result(&s->ssl);
  text[0] = '\0';
  if (flags == 0 || flags == (uint32_t)-1) return text;
  char info[160];
  mbedtls_x509_crt_verify_info(info, sizeof info, "", flags);
  for (char *p = info; *p; p++)
    if (*p == '\n') *p = *(p + 1) ? ';' : '\0';
  snprintf(text, cap, " (%s)", info);
  return text;
}

int mspinel_ssl_connect(void *session, int fd, const char *host, int verify, const char *ca, size_t ca_n,
                        const char *cert, size_t cert_n, const char *key, size_t key_n, int timeout_ms) {
  session_t *s = session;
  if (s->open) return mspinel_fail(-1, "SSL: already connected");
  memset(s, 0, sizeof *s);
  s->open = true;
  s->fd = fd;
  mbedtls_ssl_init(&s->ssl);
  mbedtls_ssl_config_init(&s->conf);
  mbedtls_x509_crt_init(&s->ca);
  mbedtls_x509_crt_init(&s->own);
  mbedtls_pk_init(&s->key);

  const char *what = "SSL configuration";
  int rc = mbedtls_ssl_config_defaults(&s->conf, MBEDTLS_SSL_IS_CLIENT, MBEDTLS_SSL_TRANSPORT_STREAM,
                                       MBEDTLS_SSL_PRESET_DEFAULT);
  if (!rc) {
    mbedtls_ssl_conf_authmode(&s->conf, verify ? MBEDTLS_SSL_VERIFY_REQUIRED : MBEDTLS_SSL_VERIFY_NONE);
    if (ca_n > 0) {
      what = "CA certificate";
      if (!(rc = parse_crt(&s->ca, ca, ca_n))) mbedtls_ssl_conf_ca_chain(&s->conf, &s->ca, NULL);
    } else if (verify) {
      what = "root certificates";
      rc = mspinel_ssl_roots(&s->conf);
    }
  }
  if (!rc && cert_n > 0) {
    what = "certificate";
    rc = parse_crt(&s->own, cert, cert_n);
    if (!rc) {
      what = "key";
      rc = parse_key(&s->key, key, key_n);
    }
    if (!rc) rc = mbedtls_ssl_conf_own_cert(&s->conf, &s->own, &s->key);
  }
  if (!rc) {
    what = "SSL setup";
    rc = mbedtls_ssl_setup(&s->ssl, &s->conf);
  }
  if (!rc && host) {
    what = "SSL hostname";
    rc = mbedtls_ssl_set_hostname(&s->ssl, host);
  }
  if (!rc) {
    what = "SSL handshake";
    mbedtls_ssl_set_bio(&s->ssl, s, bio_send, bio_recv, NULL);
    set_deadline(s, timeout_ms);
    while ((rc = mbedtls_ssl_handshake(&s->ssl)) == MBEDTLS_ERR_SSL_WANT_READ || rc == MBEDTLS_ERR_SSL_WANT_WRITE) {}
  }
  if (rc) {
    char why[176];
    /* the roots' callback (ESP-IDF's bundle) refuses a chain without saying why */
    if (rc == MBEDTLS_ERR_X509_FATAL_ERROR && verify && ca_n == 0)
      rc = mspinel_fail(-1, "%s: the server's certificate is not signed by a CA the firmware carries", what);
    else rc = fail(rc, what, verdict(s, why, sizeof why));
    session_free(s);
    return rc;
  }
  return 0;
}

int mspinel_ssl_write(void *session, const char *data, size_t n, int timeout_ms) {
  session_t *s = session;
  if (!s->open) return closed("SSL write");
  set_deadline(s, timeout_ms);
  size_t done = 0;
  while (done < n) {
    int rc = mbedtls_ssl_write(&s->ssl, (const unsigned char *)data + done, n - done);
    if (rc == MBEDTLS_ERR_SSL_WANT_READ || rc == MBEDTLS_ERR_SSL_WANT_WRITE) continue;
    if (rc < 0) return fail(rc, "SSL write", "");
    done += rc;
  }
  return (int)done;
}

/* the end is the server's close_notify, or the connection closed */
int mspinel_ssl_read(void *session, void *buf, size_t max, int timeout_ms) {
  session_t *s = session;
  if (!s->open) return closed("SSL read");
  if (max == 0) return 0;
  set_deadline(s, timeout_ms);
  for (;;) {
    int rc = mbedtls_ssl_read(&s->ssl, buf, max);
    if (rc == MBEDTLS_ERR_SSL_WANT_READ || rc == MBEDTLS_ERR_SSL_WANT_WRITE) continue;
#ifdef MBEDTLS_ERR_SSL_RECEIVED_NEW_SESSION_TICKET
    if (rc == MBEDTLS_ERR_SSL_RECEIVED_NEW_SESSION_TICKET) continue;
#endif
    if (rc == MBEDTLS_ERR_SSL_PEER_CLOSE_NOTIFY || rc == MBEDTLS_ERR_NET_CONN_RESET) rc = 0;
    if (rc < 0) return fail(rc, "SSL read", "");
    return rc;
  }
}

int mspinel_ssl_pending(void *session) {
  session_t *s = session;
  return s->open ? (int)mbedtls_ssl_get_bytes_avail(&s->ssl) : 0;
}

int mspinel_ssl_verify_result(void *session) {
  session_t *s = session;
  return s->open ? (int)mbedtls_ssl_get_verify_result(&s->ssl) : -1;
}

const char *mspinel_ssl_version(void *session) {
  session_t *s = session;
  return s->open ? mbedtls_ssl_get_version(&s->ssl) : "";
}

const char *mspinel_ssl_cipher(void *session) {
  session_t *s = session;
  return s->open ? mbedtls_ssl_get_ciphersuite(&s->ssl) : "";
}

int mspinel_ssl_close(void *session) {
  session_t *s = session;
  if (!s->open) return 0;
  set_deadline(s, 1000);
  mbedtls_ssl_close_notify(&s->ssl);
  session_free(s);
  return 0;
}

int mspinel_ssl_free(void *session) {
  session_t *s = session;
  if (s->open) session_free(s);
  return 0;
}
