/* What Spinel's sockets need of lwIP that ESP-IDF leaves out. The linker
   sends the calls here (--wrap), and takes this file only when there are any.

   lwIP's start by the first socket or lookup: ESP-IDF leaves it to the
   program (esp_netif_init), and a socket before it is a crash. A program
   that talks to itself alone brings no interface up, which would do it. */
#include <errno.h>
#include <stdbool.h>
#include "esp_netif.h"
#include "lwip/netdb.h"
#include "lwip/sockets.h"
#include "mspinel_os.h"

int __real_lwip_socket(int domain, int type, int protocol);
int __real_lwip_connect(int fd, const struct sockaddr *a, socklen_t n);
int __real_lwip_getaddrinfo(const char *host, const char *service, const struct addrinfo *hints, struct addrinfo **res);

static bool start(void) {
  static volatile enum { NO, STARTING, YES } started;
  mspinel_os_lock();
  int was = started;
  if (was == NO) started = STARTING;
  mspinel_os_unlock();
  if (was == NO) started = esp_netif_init() == ESP_OK ? YES : NO;
  while (started == STARTING) mspinel_os_sleep_ms(1);
  return started == YES;
}

int __wrap_lwip_socket(int domain, int type, int protocol) {
  if (start()) return __real_lwip_socket(domain, type, protocol);
  errno = ENOMEM;
  return -1;
}

/* a reset while connecting is a port nobody listens on, which lwIP does not
   tell from any other reset */
int __wrap_lwip_connect(int fd, const struct sockaddr *a, socklen_t n) {
  int rc = __real_lwip_connect(fd, a, n);
  if (rc != 0 && errno == ECONNRESET) errno = ECONNREFUSED;
  return rc;
}

int __wrap_lwip_getaddrinfo(const char *host, const char *service, const struct addrinfo *hints,
                            struct addrinfo **res) {
  return start() ? __real_lwip_getaddrinfo(host, service, hints, res) : EAI_MEMORY;
}
