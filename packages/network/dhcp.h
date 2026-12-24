/* The DHCP server behind the access point: what it answers, apart from how
   it gets there (network.c), so test/host/c/dhcp_test.c can run it. */
#ifndef RPSPINEL_DHCP_H
#define RPSPINEL_DHCP_H
#include <stddef.h>
#include <stdint.h>

#define DHCP_LEASES 8 /* the most stations that get an address */
#define DHCP_REPLY  300 /* bytes: what old clients want at least */

typedef struct {
  uint8_t address[4]; /* the server's; the stations' follow it, one by one */
  uint8_t netmask[4];
  int leases;         /* up to DHCP_LEASES */
  uint8_t macs[DHCP_LEASES][6];
  uint32_t used[DHCP_LEASES]; /* when it was last asked for, 0: never */
  uint32_t clock;
} dhcp_server;

/* Answers the length of the reply to a message of len bytes, written to
   reply (DHCP_REPLY bytes), or 0 for none. */
size_t dhcp_answer(dhcp_server *s, const uint8_t *message, size_t len, uint8_t *reply);

#endif
