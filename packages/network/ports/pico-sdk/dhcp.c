/* A DHCP server (RFC 2131) small enough for an access point: a station
   keeps the address its MAC was given, and when all are given the one
   asked for longest ago goes to the newcomer. */
#include <stdbool.h>
#include <string.h>
#include "dhcp.h"

enum { DISCOVER = 1, OFFER = 2, REQUEST = 3, ACK = 5, NAK = 6 };
enum { NETMASK = 1, ROUTER = 3, DNS = 6, REQUESTED = 50, LEASE = 51, TYPE = 53, SERVER = 54, END = 255 };
/* where the fields of a message are */
enum {
  OP = 0,
  HTYPE = 1,
  HLEN = 2,
  XID = 4,
  CIADDR = 12,
  YIADDR = 16,
  SIADDR = 20,
  CHADDR = 28,
  COOKIE = 236,
  OPTIONS = 240
};
#define LEASE_SECONDS (24 * 60 * 60)

static const uint8_t cookie[4] = { 99, 130, 83, 99 };

/* the option's bytes, or NULL when it is missing or shorter than size */
static const uint8_t *option(const uint8_t *m, size_t len, int wanted, size_t size) {
  for (size_t i = OPTIONS; i < len && m[i] != END;) {
    if (m[i] == 0) { /* padding */
      i++;
      continue;
    }
    if (i + 2 > len || i + 2 + m[i + 1] > len) return NULL;
    if (m[i] == wanted) return m[i + 1] >= size ? m + i + 2 : NULL;
    i += 2 + (size_t)m[i + 1];
  }
  return NULL;
}

/* the lease of a MAC; for a new one, the first never given or else the one
   asked for longest ago */
static int lease_of(dhcp_server *s, const uint8_t *mac, bool make) {
  int pick = -1;
  for (int i = 0; i < s->leases; i++) {
    if (s->used[i] && memcmp(s->macs[i], mac, 6) == 0) {
      pick = i;
      break;
    }
  }
  if (pick < 0 && make) {
    pick = 0;
    for (int i = 1; i < s->leases; i++)
      if (s->used[i] < s->used[pick]) pick = i;
    memcpy(s->macs[pick], mac, 6);
  }
  if (pick >= 0) s->used[pick] = ++s->clock;
  return pick;
}

static uint8_t *put(uint8_t *p, uint8_t code, const void *data, uint8_t n) {
  *p++ = code;
  *p++ = n;
  memcpy(p, data, n);
  return p + n;
}

size_t dhcp_answer(dhcp_server *s, const uint8_t *m, size_t len, uint8_t *reply) {
  if (len < OPTIONS || m[OP] != 1 || m[HTYPE] != 1 || m[HLEN] != 6 || memcmp(m + COOKIE, cookie, 4) != 0) return 0;
  const uint8_t *type = option(m, len, TYPE, 1), *server = option(m, len, SERVER, 4);
  if (!type || (*type != DISCOVER && *type != REQUEST)) return 0;
  /* the client took another server's offer */
  if (server && memcmp(server, s->address, 4) != 0) return 0;

  uint8_t kind = *type == DISCOVER ? OFFER : ACK, address[4];
  int i = lease_of(s, m + CHADDR, *type == DISCOVER);
  memcpy(address, s->address, 4);
  address[3] = (uint8_t)(address[3] + 1 + i);
  if (*type == REQUEST) {
    /* an address of another network, or from before a restart: NAK, and
       the client starts over */
    const uint8_t *asked = option(m, len, REQUESTED, 4);
    if (!asked) asked = m + CIADDR;
    if (i < 0 || memcmp(asked, address, 4) != 0) kind = NAK;
  }

  memset(reply, 0, DHCP_REPLY);
  reply[OP] = 2;
  reply[HTYPE] = 1;
  reply[HLEN] = 6;
  memcpy(reply + XID, m + XID, 4);
  memcpy(reply + 10, m + 10, 2); /* flags */
  memcpy(reply + CHADDR, m + CHADDR, 16);
  memcpy(reply + COOKIE, cookie, 4);
  uint8_t *p = put(reply + OPTIONS, TYPE, &kind, 1);
  p = put(p, SERVER, s->address, 4);
  if (kind != NAK) {
    static const uint8_t lease[4] = { (uint8_t)(LEASE_SECONDS >> 24), (uint8_t)(LEASE_SECONDS >> 16),
                                      (uint8_t)(LEASE_SECONDS >> 8), (uint8_t)LEASE_SECONDS };
    memcpy(reply + YIADDR, address, 4);
    memcpy(reply + SIADDR, s->address, 4);
    p = put(p, LEASE, lease, 4);
    p = put(p, NETMASK, s->netmask, 4);
    p = put(p, ROUTER, s->address, 4);
    p = put(p, DNS, s->address, 4);
  }
  *p = END;
  return DHCP_REPLY;
}
