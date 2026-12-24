/* lwIP's name resolution, as functions (port/sockets.c); gai_strerror,
   which lwIP lacks, is there too, with the messages glibc gives. */
#ifndef RPSPINEL_NETDB_H
#define RPSPINEL_NETDB_H
#include <sys/socket.h>
#include "lwip/netdb.h"
#ifdef __cplusplus
extern "C" {
#endif
int getaddrinfo(const char *node, const char *service, const struct addrinfo *hints, struct addrinfo **res);
void freeaddrinfo(struct addrinfo *a);
const char *gai_strerror(int e);
int getnameinfo(const struct sockaddr *a, socklen_t al, char *host, socklen_t hl, char *serv, socklen_t sl, int flags);
#ifdef __cplusplus
}
#endif
#define NI_MAXHOST     1025
#define NI_MAXSERV     32
#define NI_NUMERICHOST 1
#define NI_NUMERICSERV 2
#define NI_DGRAM       16
#ifndef EAI_AGAIN
#define EAI_AGAIN (-3)
#endif
#ifndef EAI_SOCKTYPE
#define EAI_SOCKTYPE (-7)
#endif
#endif
