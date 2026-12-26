/* packages/network/ports/pico-sdk/dhcp.c on the host: the messages a station sends, and
   what comes back. */
#include <stdio.h>
#include "../../../packages/network/ports/pico-sdk/dhcp.c"

static int failures;
#define CHECK(what, cond)              \
  do {                                 \
    if (!(cond)) {                     \
      printf("FAIL dhcp: %s\n", what); \
      failures++;                      \
    }                                  \
  } while (0)

static uint8_t message[320], reply[DHCP_REPLY];

static size_t build(int type, uint8_t mac, const uint8_t *requested, const uint8_t *server) {
  memset(message, 0, sizeof message);
  message[OP] = message[HTYPE] = 1;
  message[HLEN] = 6;
  memcpy(message + XID, "\x11\x22\x33\x44", 4);
  message[CHADDR + 5] = mac;
  memcpy(message + COOKIE, cookie, 4);
  uint8_t *p = message + OPTIONS, t = (uint8_t)type;
  *p++ = 0; /* padding is skipped */
  p = put(p, 12, "station", 7);
  p = put(p, TYPE, &t, 1);
  if (requested) p = put(p, REQUESTED, requested, 4);
  if (server) p = put(p, SERVER, server, 4);
  *p++ = END;
  return (size_t)(p - message);
}

static int kind(void) {
  const uint8_t *t = option(reply, sizeof reply, TYPE, 1);
  return t ? *t : 0;
}

static int offered(dhcp_server *s, uint8_t mac) {
  size_t n = dhcp_answer(s, message, build(DISCOVER, mac, NULL, NULL), reply);
  return n && kind() == OFFER ? reply[YIADDR + 3] : -1;
}

int main(void) {
  dhcp_server s = { .address = { 192, 168, 4, 1 }, .netmask = { 255, 255, 255, 0 }, .leases = 3 };
  uint8_t two[4] = { 192, 168, 4, 2 }, elsewhere[4] = { 10, 0, 0, 7 };

  CHECK("the first station is offered .2", offered(&s, 1) == 2);
  CHECK("the transaction is the station's", memcmp(reply + XID, "\x11\x22\x33\x44", 4) == 0 && reply[CHADDR + 5] == 1);
  const uint8_t *router = option(reply, sizeof reply, ROUTER, 4), *mask = option(reply, sizeof reply, NETMASK, 4);
  CHECK("with the router and the netmask", router && memcmp(router, s.address, 4) == 0 && mask && mask[2] == 255);

  CHECK("its request is acknowledged",
        dhcp_answer(&s, message, build(REQUEST, 1, two, s.address), reply) && kind() == ACK && reply[YIADDR + 3] == 2);
  CHECK("so is a renewal, by its address alone",
        (build(REQUEST, 1, NULL, NULL), memcpy(message + CIADDR, two, 4), dhcp_answer(&s, message, 300, reply)) &&
            kind() == ACK);
  CHECK("another network's address is refused",
        dhcp_answer(&s, message, build(REQUEST, 1, elsewhere, NULL), reply) && kind() == NAK && reply[YIADDR] == 0);
  CHECK("an unknown station's request too",
        dhcp_answer(&s, message, build(REQUEST, 9, two, NULL), reply) && kind() == NAK);
  CHECK("one for another server is not answered",
        dhcp_answer(&s, message, build(REQUEST, 1, two, elsewhere), reply) == 0);

  CHECK("the next stations get the next addresses", offered(&s, 2) == 3 && offered(&s, 3) == 4);
  CHECK("each keeps its own", offered(&s, 1) == 2 && offered(&s, 2) == 3);
  CHECK("with none left, the longest unused goes", offered(&s, 4) == 4);

  CHECK("a reply is not answered",
        (build(DISCOVER, 1, NULL, NULL), message[OP] = 2, dhcp_answer(&s, message, 300, reply)) == 0);
  size_t n = build(DISCOVER, 1, NULL, NULL);
  message[OPTIONS + 2] = 200; /* an option longer than the message */
  CHECK("nor a broken one", dhcp_answer(&s, message, n, reply) == 0);
  for (size_t len = 0; len < 260; len++) dhcp_answer(&s, message, len, reply); /* the sanitizer watches */
  if (!failures) printf("ok dhcp\n");
  return failures != 0;
}
