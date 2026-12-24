/* lwIP's addresses (with the sockets, in one header there) */
#ifndef RPSPINEL_NETINET_IN_H
#define RPSPINEL_NETINET_IN_H
#include <sys/socket.h>
#include "lwip/def.h"
#include "lwip/inet.h"
/* IPv6's socket address, which lwIP leaves out with it (sys/socket.h) */
struct sockaddr_in6 {
  uint8_t sin6_len;
  sa_family_t sin6_family;
  in_port_t sin6_port;
  uint32_t sin6_flowinfo;
  struct in6_addr sin6_addr;
  uint32_t sin6_scope_id;
};
#ifndef INET6_ADDRSTRLEN
#define INET6_ADDRSTRLEN 46
#endif
#ifndef IPPROTO_IPV6
#define IPPROTO_IPV6 41
#endif
#ifndef IPV6_V6ONLY
#define IPV6_V6ONLY 27
#endif
#endif
