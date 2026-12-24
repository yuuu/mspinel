/* picolibc has no <poll.h>. Declared here with lwIP's values and struct
   (lwip/sockets.h leaves its own out when POLLIN is defined), so one
   array serves the console and the sockets; port/sp_pico.c defines poll. */
#ifndef RPSPINEL_POLL_H
#define RPSPINEL_POLL_H
#define POLLIN     0x1
#define POLLOUT    0x2
#define POLLERR    0x4
#define POLLNVAL   0x8
#define POLLRDNORM 0x10
#define POLLRDBAND 0x20
#define POLLPRI    0x40
#define POLLWRNORM 0x80
#define POLLWRBAND 0x100
#define POLLHUP    0x200
typedef unsigned int nfds_t;
struct pollfd {
  int fd;
  short events;
  short revents;
};
#ifdef __cplusplus
extern "C" {
#endif
int poll(struct pollfd *fds, nfds_t n, int timeout_ms);
#ifdef __cplusplus
}
#endif
#endif
