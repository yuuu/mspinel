/* The contract of the ssl_socket package: TLS client sessions over a
   connected socket. ssl_socket.rb binds the first part, which ssl_socket.c
   has for every port on its SDK's Mbed TLS; the second is each port's
   (ports/<sdk>/ssl_socket.c).

   A session is memory Ruby owns (an IO::Buffer, which never moves: Mbed
   TLS's contexts point into it). What Mbed TLS allocates for it is freed by
   mspinel_ssl_close or mspinel_ssl_free. Calls answer 0 or a count, or below 0
   with the reason in mspinel_reason() (mspinel_err.h). timeout_ms bounds a
   call, -1 for no limit. */
#ifndef MSPINEL_SSL_SOCKET_H
#define MSPINEL_SSL_SOCKET_H
#include <stddef.h>

/* the failure of a call that ran out of time; any other is -1 */
#define MSPINEL_SSL_TIMED_OUT -2

int mspinel_ssl_size(void);

/* Handshakes over the connected socket fd. host names the server for SNI
   and the certificate check (NULL for neither). ca (PEM) are the
   certificates to verify it against, the port's own when empty; cert and
   key (PEM, or empty) are the client's. */
int mspinel_ssl_connect(void *session, int fd, const char *host, int verify, const char *ca, size_t ca_n,
                        const char *cert, size_t cert_n, const char *key, size_t key_n, int timeout_ms);
int mspinel_ssl_write(void *session, const char *data, size_t n, int timeout_ms);
/* up to max bytes, waiting for the first; 0 at the end */
int mspinel_ssl_read(void *session, void *buf, size_t max, int timeout_ms);
/* decrypted bytes waiting, readable without the socket */
int mspinel_ssl_pending(void *session);
/* Mbed TLS's verification flags for the server's certificate: 0, verified */
int mspinel_ssl_verify_result(void *session);
const char *mspinel_ssl_version(void *session);
const char *mspinel_ssl_cipher(void *session);
/* Says goodbye to the server, without waiting long, and frees the session.
   The socket is the caller's to close. */
int mspinel_ssl_close(void *session);
/* Frees it without a word: the program is ending, and the descriptor may be
   closed by now, or another socket's. */
int mspinel_ssl_free(void *session);

/* ---- each port ---- */

struct mbedtls_ssl_config;
/* Has conf verify servers against the root certificates the firmware
   carries; Mbed TLS's error, or 0. */
int mspinel_ssl_roots(struct mbedtls_ssl_config *conf);

#endif
