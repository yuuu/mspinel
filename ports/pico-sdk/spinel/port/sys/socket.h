/* The sockets: lwIP's types and constants, and the calls under their POSIX
   names as functions (port/sockets.c), not lwIP's macros, which would
   rename a struct member called send or close. */
#ifndef MSPINEL_SYS_SOCKET_H
#define MSPINEL_SYS_SOCKET_H
#include <sys/types.h>
#include <sys/select.h>
#include <sys/time.h>
#include <poll.h>
#include "lwip/sockets.h"
/* Families lwIP does not have here (IPv4 alone, lwipopts.h), for the code
   that names them: socket answers EAFNOSUPPORT. lwIP's own AF_INET6 is
   AF_UNSPEC then, which any address would pass for. */
#undef AF_INET6
#undef PF_INET6
#define AF_INET6 10
#define PF_INET6 AF_INET6
#ifndef AF_UNIX
#define AF_UNIX 1
#define PF_UNIX AF_UNIX
#endif
/* what Spinel's recvmsg looks for; lwIP passes no descriptors */
#ifndef SCM_RIGHTS
#define SCM_RIGHTS 1
#endif
#ifdef __cplusplus
extern "C" {
#endif
int socket(int domain, int type, int protocol);
int bind(int fd, const struct sockaddr *a, socklen_t n);
int connect(int fd, const struct sockaddr *a, socklen_t n);
int listen(int fd, int backlog);
int accept(int fd, struct sockaddr *a, socklen_t *n);
int shutdown(int fd, int how);
ssize_t send(int fd, const void *b, size_t n, int flags);
ssize_t recv(int fd, void *b, size_t n, int flags);
ssize_t sendto(int fd, const void *b, size_t n, int flags, const struct sockaddr *a, socklen_t al);
ssize_t recvfrom(int fd, void *b, size_t n, int flags, struct sockaddr *a, socklen_t *al);
ssize_t sendmsg(int fd, const struct msghdr *m, int flags);
ssize_t recvmsg(int fd, struct msghdr *m, int flags);
int getsockopt(int fd, int level, int name, void *v, socklen_t *n);
int setsockopt(int fd, int level, int name, const void *v, socklen_t n);
int getsockname(int fd, struct sockaddr *a, socklen_t *n);
int getpeername(int fd, struct sockaddr *a, socklen_t *n);
#ifdef __cplusplus
}
#endif
#ifndef SOMAXCONN
#define SOMAXCONN 4
#endif
#endif
