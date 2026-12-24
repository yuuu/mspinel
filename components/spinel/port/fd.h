/* File descriptors: 0 to 2 are the console and 3 /dev/null, which
   Spinel puts under an IO that is closed (sp_pico.c); those from
   RPSPINEL_SOCKET_FD on are lwIP's sockets (sockets.c). There are no other
   files: the SDK has no file system.

   The sockets register what read, write and the rest do with one of
   theirs when the first is made, so that a program without sockets links
   no lwIP. */
#ifndef RPSPINEL_FD_H
#define RPSPINEL_FD_H
#include <poll.h>
#include <sys/stat.h>
#include <sys/types.h>

#define RPSPINEL_NULL_FD   3 /* one for every open of it: it has no state */
#define RPSPINEL_SOCKET_FD 4

typedef struct {
  ssize_t (*read)(int fd, void *buf, size_t n);
  ssize_t (*write)(int fd, const void *buf, size_t n);
  int (*close)(int fd);
  int (*fcntl)(int fd, int cmd, int arg);
  int (*poll)(struct pollfd *fds, nfds_t n, int timeout_ms);
} rpspinel_socket_ops;
extern const rpspinel_socket_ops *rpspinel_sockets; /* NULL before the first */

#endif
