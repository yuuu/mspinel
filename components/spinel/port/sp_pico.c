/* Pico SDK stand-ins for the POSIX calls the Spinel runtime makes and
   neither picolibc nor the SDK provides: the console's file descriptors,
   the clocks and the sleeps on the chip's timer, randomness, and, for the
   rest, a failure of the kind an unsupported call has on a POSIX system
   (-1 with errno), so that the runtime takes the fallback it already has
   for that answer instead of failing to link:

   - files: there is no file system, so none is ever found (ENOENT);
   - signals: no handler is installed; no fault report, no trap;
   - processes and pipes: system answers nil, backticks "", and
     Process.wait raises Errno::ECHILD;
   - users: a single one, with every id 0.

   Spinel's lib/newlib headers declare what picolibc leaves out, and define
   inline the calls that only fail (mmap, so the slab allocator is off and
   the program body runs on the calling task's own stack; *context, so
   Fiber.new fails at its stack). The headers beside this file add what is
   the port's own. sockets.c has the calls on lwIP. */
#include <errno.h>
#include <fcntl.h>
#include <signal.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <dirent.h>
#include <sys/resource.h>
#include <sys/stat.h>
#include <sys/time.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <time.h>
#include <unistd.h>
#include <limits.h>
#include <poll.h>
#include <sys/select.h>
#include "pico/rand.h"
#include "pico/time.h"
#include "FreeRTOS.h"
#include "semphr.h"
#include "task.h"
#include "console.h"
#include "fd.h"

/* ---- descriptors ---- */

const rpspinel_socket_ops *rpspinel_sockets;

static int is_console(int fd) { return fd >= 0 && fd <= 2; }

/* always ready, whatever lwIP says */
static int is_local(int fd) { return is_console(fd) || fd == RPSPINEL_NULL_FD; }

static int bad_fd(void) {
  errno = EBADF;
  return -1;
}

ssize_t read(int fd, void *buf, size_t n) {
  if (is_console(fd)) return (ssize_t)rpspinel_console_read(buf, n);
  if (fd == RPSPINEL_NULL_FD) return 0;
  return rpspinel_sockets ? rpspinel_sockets->read(fd, buf, n) : bad_fd();
}

ssize_t write(int fd, const void *buf, size_t n) {
  if (is_console(fd)) {
    rpspinel_console_write(buf, n);
    return (ssize_t)n;
  }
  if (fd == RPSPINEL_NULL_FD) return (ssize_t)n;
  return rpspinel_sockets ? rpspinel_sockets->write(fd, buf, n) : bad_fd();
}

int close(int fd) {
  if (is_local(fd)) return 0;
  return rpspinel_sockets ? rpspinel_sockets->close(fd) : bad_fd();
}

int fcntl(int fd, int cmd, ...) {
  va_list ap;
  va_start(ap, cmd);
  int arg = va_arg(ap, int);
  va_end(ap);
  if (is_local(fd)) return cmd == F_GETFL ? O_RDWR : 0;
  return rpspinel_sockets ? rpspinel_sockets->fcntl(fd, cmd, arg) : bad_fd();
}

int isatty(int fd) {
  if (is_console(fd)) return 1;
  errno = ENOTTY;
  return 0;
}

int fstat(int fd, struct stat *st) {
  if (!is_local(fd) && !rpspinel_sockets) return bad_fd();
  memset(st, 0, sizeof *st);
  st->st_mode = is_local(fd) ? S_IFCHR | 0666 : S_IFSOCK | 0666;
  return 0;
}

off_t lseek(int fd, off_t offset, int whence) {
  (void)fd;
  (void)offset;
  (void)whence;
  errno = ESPIPE;
  return -1;
}

/* picolibc's lseek for streams */
off_t lseek64(int fd, off_t offset, int whence) { return lseek(fd, offset, whence); }

/* The console is always writable: a write waits in its driver. Sockets
   wait in lwIP's poll; when the console's input is waited for as well, the
   two are looked at in turn. */
int poll(struct pollfd *fds, nfds_t n, int timeout_ms) {
  absolute_time_t end = make_timeout_time_ms(timeout_ms < 0 ? 0 : (uint32_t)timeout_ms);
  nfds_t local = 0;
  for (nfds_t i = 0; i < n; i++) local += is_local(fds[i].fd);
  if (local == 0 && rpspinel_sockets) return rpspinel_sockets->poll(fds, n, timeout_ms);
  for (;;) {
    int ready = 0;
    if (rpspinel_sockets && local < n) {
      /* lwIP would call these descriptors bad: hidden from it */
      for (nfds_t i = 0; i < n; i++)
        if (is_local(fds[i].fd)) fds[i].fd = -1 - fds[i].fd;
      rpspinel_sockets->poll(fds, n, 0);
      for (nfds_t i = 0; i < n; i++)
        if (fds[i].fd < 0 && fds[i].fd >= -1 - RPSPINEL_NULL_FD) fds[i].fd = -1 - fds[i].fd;
    }
    for (nfds_t i = 0; i < n; i++) {
      if (fds[i].fd == RPSPINEL_NULL_FD) {
        fds[i].revents = fds[i].events & (POLLIN | POLLOUT);
      } else if (is_console(fds[i].fd)) {
        fds[i].revents = fds[i].events & POLLOUT;
        if ((fds[i].events & POLLIN) && rpspinel_console_readable()) fds[i].revents |= POLLIN;
      } else if (fds[i].fd < 0) {
        fds[i].revents = 0;
      } else if (!rpspinel_sockets) {
        fds[i].revents = POLLNVAL;
      }
      if (fds[i].revents) ready++;
    }
    if (ready || (timeout_ms >= 0 && time_reached(end))) return ready;
    vTaskDelay(pdMS_TO_TICKS(5));
  }
}

int select(int n, fd_set *r, fd_set *w, fd_set *e, struct timeval *timeout) {
  struct pollfd fds[FD_SETSIZE < 32 ? FD_SETSIZE : 32];
  nfds_t count = 0;
  for (int fd = 0; fd < n; fd++) {
    short events = (short)((r && FD_ISSET(fd, r) ? POLLIN : 0) | (w && FD_ISSET(fd, w) ? POLLOUT : 0));
    if (!events && !(e && FD_ISSET(fd, e))) continue;
    if (count == sizeof fds / sizeof *fds) {
      errno = EINVAL;
      return -1;
    }
    fds[count++] = (struct pollfd){ .fd = fd, .events = events };
  }
  int ms = -1;
  if (timeout) {
    int64_t wait = (int64_t)timeout->tv_sec * 1000 + (timeout->tv_usec + 999) / 1000;
    ms = wait > INT_MAX ? INT_MAX : (int)wait;
  }
  if (poll(fds, count, ms) < 0) return -1;
  if (r) FD_ZERO(r);
  if (w) FD_ZERO(w);
  if (e) FD_ZERO(e);
  int ready = 0;
  for (nfds_t i = 0; i < count; i++) {
    /* a hang-up or an error is there to be read */
    if (r && (fds[i].events & POLLIN) && (fds[i].revents & (POLLIN | POLLHUP | POLLERR))) FD_SET(fds[i].fd, r), ready++;
    if (w && (fds[i].events & POLLOUT) && (fds[i].revents & (POLLOUT | POLLERR))) FD_SET(fds[i].fd, w), ready++;
  }
  return ready;
}

/* clang-format off */
/* ---- files: none but /dev/null ---- */
static int no_file(void) { errno = ENOENT; return -1; }
static int nosys(void) { errno = ENOSYS; return -1; }

int open(const char *path, int flags, ...) { (void)flags; return strcmp(path, "/dev/null") == 0 ? RPSPINEL_NULL_FD : no_file(); }
int stat(const char *path, struct stat *st) { (void)path; (void)st; return no_file(); }
int lstat(const char *path, struct stat *st) { return stat(path, st); }
int access(const char *path, int mode) { (void)path; (void)mode; return no_file(); }
int faccessat(int d, const char *path, int mode, int fl) { (void)d; (void)fl; return access(path, mode); }
int unlink(const char *path) { (void)path; return no_file(); }
int rmdir(const char *path) { (void)path; return no_file(); }
int rename(const char *a, const char *b) { (void)a; (void)b; return no_file(); }
int chmod(const char *path, mode_t m) { (void)path; (void)m; return no_file(); }
int chdir(const char *path) { (void)path; return no_file(); }
int truncate(const char *path, off_t n) { (void)path; (void)n; return no_file(); }
ssize_t readlink(const char *path, char *b, size_t n) { (void)path; (void)b; (void)n; return no_file(); }
DIR *opendir(const char *path) { (void)path; errno = ENOENT; return NULL; }
struct dirent *readdir(DIR *d) { (void)d; return NULL; }
int closedir(DIR *d) { (void)d; return 0; }
int dirfd(DIR *d) { (void)d; return nosys(); }
void rewinddir(DIR *d) { (void)d; }
long telldir(DIR *d) { (void)d; return -1; }
void seekdir(DIR *d, long n) { (void)d; (void)n; }
char *realpath(const char *p, char *b) { (void)p; (void)b; errno = ENOENT; return NULL; }
int mkdir(const char *path, mode_t m) { (void)path; (void)m; return nosys(); }
int link(const char *a, const char *b) { (void)a; (void)b; return nosys(); }
int symlink(const char *a, const char *b) { (void)a; (void)b; return nosys(); }
int mkfifo(const char *path, mode_t m) { (void)path; (void)m; return nosys(); }
int chown(const char *path, uid_t u, gid_t g) { (void)path; (void)u; (void)g; return nosys(); }
int utimensat(int d, const char *p, const struct timespec t[2], int f) { (void)d; (void)p; (void)t; (void)f; return nosys(); }
int utimes(const char *p, const struct timeval t[2]) { (void)p; (void)t; return nosys(); }
int ftruncate(int fd, off_t n) { (void)fd; (void)n; return nosys(); }
int fsync(int fd) { (void)fd; return 0; }
int fchmod(int fd, mode_t m) { (void)fd; (void)m; return nosys(); }
int flock(int fd, int op) { (void)fd; (void)op; return nosys(); }
mode_t umask(mode_t m) { (void)m; return 022; }
int dup(int fd) { (void)fd; return nosys(); }
int dup2(int fd, int to) { (void)fd; (void)to; return nosys(); }
int pipe(int fds[2]) { (void)fds; return nosys(); }
int chroot(const char *p) { (void)p; return nosys(); }
char *getcwd(char *b, size_t n) {
  if (!b || n < 2) { errno = ERANGE; return NULL; }
  return strcpy(b, "/");
}

/* ---- signals ---- */
int sigaction(int s, const struct sigaction *a, struct sigaction *o) { (void)s; (void)a; (void)o; return nosys(); }
int sigprocmask(int how, const sigset_t *s, sigset_t *o) { (void)how; (void)s; (void)o; return 0; }
int kill(pid_t p, int s) { (void)p; (void)s; return nosys(); }
unsigned alarm(unsigned s) { (void)s; return 0; }

/* ---- users: one, with every id 0 ---- */
uid_t getuid(void) { return 0; }
uid_t geteuid(void) { return 0; }
gid_t getgid(void) { return 0; }
gid_t getegid(void) { return 0; }
int setuid(uid_t u) { (void)u; return nosys(); }
int setgid(gid_t g) { (void)g; return nosys(); }
int getgroups(int n, gid_t *g) { (void)n; (void)g; return 0; }

/* ---- processes: none to start or wait for ---- */
pid_t getpid(void) { return 1; }
pid_t getppid(void) { return 0; }
pid_t fork(void) { return nosys(); }
int execl(const char *p, const char *a, ...) { (void)p; (void)a; return nosys(); }
int execv(const char *p, char *const a[]) { (void)p; (void)a; return nosys(); }
int execvp(const char *f, char *const a[]) { (void)f; (void)a; return nosys(); }
pid_t wait(int *st) { (void)st; errno = ECHILD; return -1; }
pid_t waitpid(pid_t p, int *st, int fl) { (void)p; (void)st; (void)fl; errno = ECHILD; return -1; }
int setpgid(pid_t p, pid_t g) { (void)p; (void)g; return nosys(); }
pid_t setsid(void) { return nosys(); }
pid_t getsid(pid_t p) { (void)p; return 0; }
pid_t getpgid(pid_t p) { (void)p; return 0; }
/* no job control: the console is never another group's (sp_io's background read check) */
pid_t getpgrp(void) { return 0; }
pid_t tcgetpgrp(int fd) { (void)fd; errno = ENOTTY; return -1; }
int system(const char *c) { (void)c; return nosys(); }
FILE *popen(const char *c, const char *m) { (void)c; (void)m; errno = ENOSYS; return NULL; }
int pclose(FILE *f) { (void)f; errno = ECHILD; return -1; }

/* ---- limits ---- */
int getrlimit(int r, struct rlimit *l) { (void)r; (void)l; return nosys(); }
int setrlimit(int r, const struct rlimit *l) { (void)r; (void)l; return nosys(); }
long sysconf(int name) {
  switch (name) {
#ifdef _SC_PAGESIZE
  case _SC_PAGESIZE: return 4096;
#endif
#ifdef _SC_NPROCESSORS_ONLN
  case _SC_NPROCESSORS_ONLN: return 2;
#endif
#ifdef _SC_NPROCESSORS_CONF
  case _SC_NPROCESSORS_CONF: return 2;
#endif
  default: errno = EINVAL; return -1;
  }
}
/* clang-format on */

/* the board's name, which DHCP gives too (lwipopts.h) */
int gethostname(char *name, size_t len) {
  if (!name || len <= strlen(RPSPINEL_HOSTNAME)) {
    errno = ENAMETOOLONG;
    return -1;
  }
  strcpy(name, RPSPINEL_HOSTNAME);
  return 0;
}

/* One stream has the console (console.c); every other one is a socket's
   and its owner's alone */
void flockfile(FILE *f) { (void)f; }
void funlockfile(FILE *f) { (void)f; }

/* picolibc keeps no list of open streams, and its fflush(NULL), which the
   runtime calls before it ends, dereferences the NULL: the console, here
   (the link wraps fflush). */
int __real_fflush(FILE *f);
int __wrap_fflush(FILE *f) { return __real_fflush(f ? f : stdout); }

/* ---- randomness ---- */

int getentropy(void *buf, size_t n) {
  if (n > 256) {
    errno = EIO;
    return -1;
  }
  for (char *p = buf; n > 0;) {
    uint64_t r = get_rand_64();
    size_t k = n < sizeof r ? n : sizeof r;
    memcpy(p, &r, k);
    p += k;
    n -= k;
  }
  return 0;
}

/* ---- time ---- */

/* The monotonic clock is the chip's microsecond timer, from boot. The
   wall clock is the same until settimeofday sets it. */
int clock_gettime(clockid_t id, struct timespec *ts) {
  if (id == CLOCK_REALTIME) {
    struct timeval tv;
    gettimeofday(&tv, NULL);
    ts->tv_sec = tv.tv_sec;
    ts->tv_nsec = (long)tv.tv_usec * 1000;
    return 0;
  }
  uint64_t us = time_us_64();
  ts->tv_sec = (time_t)(us / 1000000);
  ts->tv_nsec = (long)(us % 1000000) * 1000;
  return 0;
}

int clock_getres(clockid_t id, struct timespec *ts) {
  (void)id;
  if (ts) *ts = (struct timespec){ .tv_nsec = 1000 };
  return 0;
}

static int64_t sleep_wake(alarm_id_t id, void *task) {
  (void)id;
  BaseType_t woken = pdFALSE;
  vTaskNotifyGiveIndexedFromISR((TaskHandle_t)task, 0, &woken);
  portYIELD_FROM_ISR(woken);
  return 0;
}

/* A sleep blocks the task on a timer alarm, so other tasks get the CPU and
   the wake-up comes at the microsecond asked for, not at a tick. When
   every alarm is taken it waits by ticks. */
int nanosleep(const struct timespec *req, struct timespec *rem) {
  if (!req || req->tv_sec < 0 || req->tv_nsec < 0 || req->tv_nsec >= 1000000000L) {
    errno = EINVAL;
    return -1;
  }
  uint64_t us = (uint64_t)req->tv_sec * 1000000 + (uint64_t)(req->tv_nsec + 999) / 1000;
  absolute_time_t end = make_timeout_time_us(us);
  rpspinel_console_flush(); /* print "."; sleep 1 shows the "." first */
  if (us < 20) {
    busy_wait_until(end);
  } else {
    alarm_id_t alarm = add_alarm_at(end, sleep_wake, xTaskGetCurrentTaskHandle(), false);
    while (!time_reached(end)) {
      if (alarm > 0) ulTaskNotifyTakeIndexed(0, pdTRUE, portMAX_DELAY);
      else vTaskDelay(1);
    }
    /* the alarm has fired, or found the time already past */
    if (alarm > 0) {
      cancel_alarm(alarm);
      ulTaskNotifyTakeIndexed(0, pdTRUE, 0);
    }
  }
  if (rem) *rem = (struct timespec){ 0 };
  return 0;
}

int usleep(useconds_t us) {
  struct timespec ts = { .tv_sec = (time_t)(us / 1000000), .tv_nsec = (long)(us % 1000000) * 1000 };
  return nanosleep(&ts, NULL);
}

unsigned sleep(unsigned s) {
  struct timespec ts = { .tv_sec = (time_t)s };
  nanosleep(&ts, NULL);
  return 0;
}

/* no signal ever comes (sleep with no argument) */
int pause(void) {
  rpspinel_console_flush();
  for (;;) vTaskDelay(portMAX_DELAY);
}

/* ---- thread-local storage ---- */

/* The SDK's reads the core's number and then that core's thread pointer. A
   task moved to the other core between the two would get another task's
   errno; with interrupts off it stays. The ABI lets this change r0 and ip
   alone. */
__attribute__((naked, used)) void __wrap___aeabi_read_tp(void) {
  __asm volatile("push {r4, lr}\n"
                 "mrs r4, primask\n"
                 "cpsid i\n"
                 "bl __real___aeabi_read_tp\n"
                 "msr primask, r4\n"
                 "pop {r4, pc}\n");
}

/* ---- FreeRTOS's hooks ---- */

void rpspinel_assert_failed(const char *file, int line) { panic("FreeRTOS assert failed: %s:%d", file, line); }

void vApplicationStackOverflowHook(TaskHandle_t task, char *name) {
  (void)task;
  panic("stack overflow in the task %s", name);
}
