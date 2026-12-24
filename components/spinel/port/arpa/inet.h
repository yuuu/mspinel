/* lwIP's address conversions, as functions (port/sockets.c). picolibc's
   header of the name has the byte order calls alone, which lwIP has too. */
#ifndef RPSPINEL_ARPA_INET_H
#define RPSPINEL_ARPA_INET_H
#include <netinet/in.h>
#undef inet_ntop
#undef inet_pton
#ifdef __cplusplus
extern "C" {
#endif
const char *inet_ntop(int af, const void *src, char *dst, socklen_t n);
int inet_pton(int af, const char *src, void *dst);
#ifdef __cplusplus
}
#endif
#endif
