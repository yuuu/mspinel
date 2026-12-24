/* POSIX's socket calls on lwIP, for Spinel's `require "socket"`
   (sp_net.c). lwIP starts with the first one: a program that opens none
   links none of this, and without an interface up (packages/network) they
   reach 127.0.0.1. */
#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <string.h>
#include <arpa/inet.h>
#include <netdb.h>
#include <sys/socket.h>
#include "pico/async_context_freertos.h"
#include "pico/lwip_freertos.h"
#include "pico.h"
#include "pico/rand.h"
#include "FreeRTOS.h"
#include "semphr.h"
#include "fd.h"
#include "net.h"

#if LWIP_SOCKET_OFFSET != RPSPINEL_SOCKET_FD
#error "lwipopts.h and fd.h disagree on the first socket's descriptor"
#endif

void rpspinel_lwip_assert(const char *message) { panic("lwIP: %s", message); }
uint32_t rpspinel_lwip_rand(void) { return get_rand_32(); }

static int fd_fcntl(int fd, int cmd, int arg) {
  switch (cmd) {
  case F_GETFD:
  case F_SETFD: return 0;
  /* lwIP takes O_NONBLOCK alone */
  case F_SETFL: return lwip_fcntl(fd, F_SETFL, arg & O_NONBLOCK);
  default: return lwip_fcntl(fd, cmd, arg);
  }
}

static const rpspinel_socket_ops ops = {
  .read = lwip_read,
  .write = lwip_write,
  .close = lwip_close,
  .fcntl = fd_fcntl,
  .poll = lwip_poll,
};

#define CONTEXT_STACK 1024 /* words */
static async_context_freertos_t context;
static volatile int state; /* 0 not started, 1 starting, 2 up, -1 failed */

async_context_t *rpspinel_net_context(void) { return state == 2 ? &context.core : NULL; }

int rpspinel_net_init(void) {
  /* two programs may come at once; the second waits for the first */
  taskENTER_CRITICAL();
  int was = state;
  if (was == 0) state = 1;
  taskEXIT_CRITICAL();
  if (was == 0) {
    async_context_freertos_config_t cfg = async_context_freertos_default_config();
    cfg.task_priority = 9; /* over lwIP's thread and the Ruby tasks */
    cfg.task_stack_size = CONTEXT_STACK;
    cfg.task_stack = pvPortMalloc(CONTEXT_STACK * sizeof(StackType_t)); /* for good */
    if (cfg.task_stack && async_context_freertos_init(&context, &cfg) && lwip_freertos_init(&context.core)) {
      rpspinel_sockets = &ops;
      state = 2;
    } else {
      state = -1;
    }
  }
  while (state == 1) vTaskDelay(1);
  if (state == 2) return 0;
  errno = ENOMEM;
  return -1;
}

int socket(int domain, int type, int protocol) {
  if (rpspinel_net_init() != 0) return -1;
  if (domain != AF_INET) {
    errno = EAFNOSUPPORT;
    return -1;
  }
  return lwip_socket(domain, type, protocol);
}

/* a reset while connecting is a port nobody listens on, which lwIP does not
   tell from any other reset */
int connect(int fd, const struct sockaddr *a, socklen_t n) {
  int rc = lwip_connect(fd, a, n);
  if (rc != 0 && errno == ECONNRESET) errno = ECONNREFUSED;
  return rc;
}

/* clang-format off */
int bind(int fd, const struct sockaddr *a, socklen_t n) { return lwip_bind(fd, a, n); }
int listen(int fd, int backlog) { return lwip_listen(fd, backlog); }
int accept(int fd, struct sockaddr *a, socklen_t *n) { return lwip_accept(fd, a, n); }
int shutdown(int fd, int how) { return lwip_shutdown(fd, how); }
ssize_t send(int fd, const void *b, size_t n, int fl) { return lwip_send(fd, b, n, fl); }
ssize_t recv(int fd, void *b, size_t n, int fl) { return lwip_recv(fd, b, n, fl); }
ssize_t sendto(int fd, const void *b, size_t n, int fl, const struct sockaddr *a, socklen_t al) { return lwip_sendto(fd, b, n, fl, a, al); }
ssize_t recvfrom(int fd, void *b, size_t n, int fl, struct sockaddr *a, socklen_t *al) { return lwip_recvfrom(fd, b, n, fl, a, al); }
ssize_t sendmsg(int fd, const struct msghdr *m, int fl) { return lwip_sendmsg(fd, m, fl); }
ssize_t recvmsg(int fd, struct msghdr *m, int fl) { return lwip_recvmsg(fd, m, fl); }
int getsockopt(int fd, int l, int o, void *v, socklen_t *n) { return lwip_getsockopt(fd, l, o, v, n); }
int setsockopt(int fd, int l, int o, const void *v, socklen_t n) { return lwip_setsockopt(fd, l, o, v, n); }
int getsockname(int fd, struct sockaddr *a, socklen_t *n) { return lwip_getsockname(fd, a, n); }
int getpeername(int fd, struct sockaddr *a, socklen_t *n) { return lwip_getpeername(fd, a, n); }
int socketpair(int d, int t, int p, int fds[2]) { (void)d; (void)t; (void)p; (void)fds; errno = EOPNOTSUPP; return -1; }
/* clang-format on */

const char *inet_ntop(int af, const void *src, char *dst, socklen_t n) {
  const uint8_t *b = src;
  char text[INET_ADDRSTRLEN];
  if (af != AF_INET) {
    errno = EAFNOSUPPORT;
    return NULL;
  }
  int len = snprintf(text, sizeof text, "%d.%d.%d.%d", b[0], b[1], b[2], b[3]);
  if ((socklen_t)len >= n) {
    errno = ENOSPC;
    return NULL;
  }
  return strcpy(dst, text);
}

/* four decimal numbers: ip4addr_aton takes "1.2" and hexadecimal too */
int inet_pton(int af, const char *src, void *dst) {
  if (af != AF_INET) {
    errno = EAFNOSUPPORT;
    return -1;
  }
  uint8_t b[4];
  for (int i = 0; i < 4; i++) {
    int v = 0, digits = 0;
    while (*src >= '0' && *src <= '9' && digits < 3) {
      v = v * 10 + (*src++ - '0');
      digits++;
    }
    if (digits == 0 || v > 255 || *src != (i < 3 ? '.' : '\0')) return 0;
    if (i < 3) src++;
    b[i] = (uint8_t)v;
  }
  memcpy(dst, b, 4);
  return 1;
}

int getaddrinfo(const char *node, const char *service, const struct addrinfo *hints, struct addrinfo **res) {
  if (rpspinel_net_init() != 0) return EAI_MEMORY;
  return lwip_getaddrinfo(node, service, hints, res);
}

void freeaddrinfo(struct addrinfo *a) { lwip_freeaddrinfo(a); }

const char *gai_strerror(int e) {
  switch (e) {
  case EAI_NONAME: return "Name or service not known";
  case EAI_SERVICE: return "Servname not supported for ai_socktype";
  case EAI_FAIL: return "Non-recoverable failure in name resolution";
  case EAI_MEMORY: return "Memory allocation failure";
  case EAI_FAMILY: return "ai_family not supported";
  default: return "Name resolution failed";
  }
}

/* numbers only: no reverse lookup */
int getnameinfo(const struct sockaddr *a, socklen_t al, char *host, socklen_t hl, char *serv, socklen_t sl, int fl) {
  const struct sockaddr_in *in = (const struct sockaddr_in *)a;
  (void)fl;
  if (al < sizeof *in || in->sin_family != AF_INET) return EAI_FAMILY;
  if (host && hl && !inet_ntop(AF_INET, &in->sin_addr, host, hl)) return EAI_MEMORY;
  if (serv && sl) snprintf(serv, sl, "%u", ntohs(in->sin_port));
  return 0;
}
