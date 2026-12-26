/* mspinel_network.h on the CYW43439 of a Pico 2 W: the station, and the
   access point with a DHCP server of our own (dhcp.c). */
#include <string.h>
#include "pico.h"
#include "radio.h"
#include "mspinel_err.h"
#include "mspinel_network.h"

#if MSPINEL_HAS_WIFI
#include "cyw43.h"
#include "cyw43_country.h"
#include "lwip/dhcp.h"
#include "lwip/netif.h"
#include "lwip/tcpip.h"
#include "lwip/udp.h"
#include "FreeRTOS.h"
#include "task.h"
#include "dhcp.h"

/* the driver's numbers for the interfaces, which are the contract's */
_Static_assert(CYW43_ITF_STA == MSPINEL_NET_WIFI && CYW43_ITF_AP == MSPINEL_NET_WIFI_AP, "interface numbers");

static uint32_t country = CYW43_COUNTRY_WORLDWIDE;
static bool initialized, sta_on, ap_on;

static int result(int err) { return err == PICO_OK ? 0 : mspinel_fail(-1, "%s", mspinel_err_name(err)); }

int mspinel_net_up(int i) {
  return initialized && i <= CYW43_ITF_AP && cyw43_tcpip_link_status(&cyw43_state, i) == CYW43_LINK_UP;
}

void mspinel_net_address(int i, int figure, unsigned char address[4]) {
  struct netif *n = &cyw43_state.netif[i];
  memcpy(address,
         figure == MSPINEL_NET_NETMASK       ? netif_ip4_netmask(n)
             : figure == MSPINEL_NET_GATEWAY ? netif_ip4_gw(n)
                                             : netif_ip4_addr(n),
         4);
}

int mspinel_net_dhcp_supplied(int ifc) {
  if (ifc != CYW43_ITF_STA || !mspinel_net_up(ifc)) return 0;
  LOCK_TCPIP_CORE();
  int supplied = dhcp_supplied_address(&cyw43_state.netif[ifc]);
  UNLOCK_TCPIP_CORE();
  return supplied;
}

int mspinel_wifi_port_init(const char *code) {
  int err = mspinel_radio_init();
  if (err != PICO_OK) return result(err);
  if (code) country = CYW43_COUNTRY(code[0], code[1], 0);
  initialized = true;
  return 0;
}

int mspinel_wifi_station(void) {
  if (!sta_on) return MSPINEL_STATION_DOWN;
  switch (cyw43_tcpip_link_status(&cyw43_state, CYW43_ITF_STA)) {
  case CYW43_LINK_UP: return MSPINEL_STATION_UP;
  case CYW43_LINK_JOIN:
  case CYW43_LINK_NOIP: return MSPINEL_STATION_JOINED;
  case CYW43_LINK_NONET:
  case CYW43_LINK_FAIL: return MSPINEL_STATION_LOST;
  case CYW43_LINK_BADAUTH: return MSPINEL_STATION_REFUSED;
  default: return MSPINEL_STATION_DOWN;
  }
}

int mspinel_wifi_join(const char *ssid, const char *password, int auth) {
  static const uint32_t auths[] = {
    [MSPINEL_WIFI_OPEN] = CYW43_AUTH_OPEN,
    [MSPINEL_WIFI_WPA] = CYW43_AUTH_WPA_TKIP_PSK,
    [MSPINEL_WIFI_WPA2] = CYW43_AUTH_WPA2_AES_PSK,
    [MSPINEL_WIFI_WPA_WPA2] = CYW43_AUTH_WPA2_MIXED_PSK,
    [MSPINEL_WIFI_WPA3] = CYW43_AUTH_WPA3_SAE_AES_PSK,
  };
  if (auth < MSPINEL_WIFI_OPEN || auth > MSPINEL_WIFI_WPA3) return mspinel_fail(-1, "no such security: %d", auth);
  if (!sta_on) cyw43_wifi_set_up(&cyw43_state, CYW43_ITF_STA, true, country);
  else if (mspinel_wifi_station() != MSPINEL_STATION_LOST) cyw43_wifi_leave(&cyw43_state, CYW43_ITF_STA);
  sta_on = true;
  if (cyw43_wifi_join(&cyw43_state, strlen(ssid), (const uint8_t *)ssid, strlen(password), (const uint8_t *)password,
                      auths[auth], NULL, CYW43_CHANNEL_NONE) != 0)
    return result(PICO_ERROR_CONNECT_FAILED);
  return 0;
}

void mspinel_wifi_leave(void) { cyw43_wifi_leave(&cyw43_state, CYW43_ITF_STA); }

int mspinel_wifi_disconnect(void) {
  if (!sta_on) return PICO_OK;
  cyw43_wifi_leave(&cyw43_state, CYW43_ITF_STA);
  CYW43_THREAD_ENTER
  cyw43_cb_tcpip_deinit(&cyw43_state, CYW43_ITF_STA);
  cyw43_state.itf_state &= (uint8_t)~(1 << CYW43_ITF_STA);
  CYW43_THREAD_EXIT
  sta_on = false;
  return PICO_OK;
}

/* ---- the access point ---- */

static struct udp_pcb *dhcp_pcb;
static dhcp_server server;

/* on lwIP's thread; the reply is broadcast, as the station has no address
   to be reached at yet */
static void on_dhcp(void *arg, struct udp_pcb *pcb, struct pbuf *p, const ip_addr_t *from, u16_t port) {
  (void)arg;
  (void)from;
  uint8_t message[576], reply[DHCP_REPLY];
  size_t len = pbuf_copy_partial(p, message, sizeof message, 0);
  pbuf_free(p);
  size_t n = dhcp_answer(&server, message, len, reply);
  if (n == 0) return;
  struct pbuf *out = pbuf_alloc(PBUF_TRANSPORT, (u16_t)n, PBUF_RAM);
  if (!out) return;
  pbuf_take(out, reply, (u16_t)n);
  udp_sendto_if(pcb, out, IP_ADDR_BROADCAST, port, &cyw43_state.netif[CYW43_ITF_AP]);
  pbuf_free(out);
}

static int start_dhcp(int leases) {
  struct netif *n = &cyw43_state.netif[CYW43_ITF_AP];
  int err = PICO_OK;
  LOCK_TCPIP_CORE();
  memset(&server, 0, sizeof server);
  server.leases = leases;
  memcpy(server.address, netif_ip4_addr(n), 4);
  memcpy(server.netmask, netif_ip4_netmask(n), 4);
  if (!dhcp_pcb && (dhcp_pcb = udp_new())) {
    ip_set_option(dhcp_pcb, SOF_BROADCAST);
    /* the station's own DHCP client has port 68; this is the server's */
    if (udp_bind(dhcp_pcb, IP_ANY_TYPE, 67) != ERR_OK) {
      udp_remove(dhcp_pcb);
      dhcp_pcb = NULL;
    } else {
      udp_bind_netif(dhcp_pcb, n);
      udp_recv(dhcp_pcb, on_dhcp, NULL);
    }
  }
  if (!dhcp_pcb) err = PICO_ERROR_INSUFFICIENT_RESOURCES;
  UNLOCK_TCPIP_CORE();
  return err;
}

int mspinel_wifi_stop_ap(void) {
  if (!ap_on) return PICO_OK;
  LOCK_TCPIP_CORE();
  if (dhcp_pcb) udp_remove(dhcp_pcb);
  dhcp_pcb = NULL;
  UNLOCK_TCPIP_CORE();
  cyw43_wifi_set_up(&cyw43_state, CYW43_ITF_AP, false, country);
  CYW43_THREAD_ENTER
  cyw43_cb_tcpip_deinit(&cyw43_state, CYW43_ITF_AP);
  cyw43_state.itf_state &= (uint8_t)~(1 << CYW43_ITF_AP);
  CYW43_THREAD_EXIT
  /* the driver's default route went to the access point as it came up */
  if (sta_on) {
    LOCK_TCPIP_CORE();
    netif_set_default(&cyw43_state.netif[CYW43_ITF_STA]);
    UNLOCK_TCPIP_CORE();
  }
  ap_on = false;
  return PICO_OK;
}

int mspinel_wifi_ap_max(void) { return DHCP_LEASES; }

int mspinel_wifi_start_ap(const char *ssid, const char *password, int channel, int leases) {
  size_t n = strlen(password);
  mspinel_wifi_stop_ap();
  cyw43_wifi_ap_set_ssid(&cyw43_state, strlen(ssid), (const uint8_t *)ssid);
  cyw43_wifi_ap_set_password(&cyw43_state, n, (const uint8_t *)password);
  cyw43_wifi_ap_set_auth(&cyw43_state, n ? CYW43_AUTH_WPA2_AES_PSK : CYW43_AUTH_OPEN);
  cyw43_wifi_ap_set_channel(&cyw43_state, (uint32_t)channel);
  cyw43_wifi_set_up(&cyw43_state, CYW43_ITF_AP, true, country);
  ap_on = true;
  if (sta_on) {
    LOCK_TCPIP_CORE();
    netif_set_default(&cyw43_state.netif[CYW43_ITF_STA]);
    UNLOCK_TCPIP_CORE();
  }
  for (int ms = 0; ms < 3000 && !mspinel_net_up(CYW43_ITF_AP); ms += 20) vTaskDelay(pdMS_TO_TICKS(20));
  int err = mspinel_net_up(CYW43_ITF_AP) ? start_dhcp(leases) : PICO_ERROR_TIMEOUT;
  if (err != PICO_OK) mspinel_wifi_stop_ap();
  return result(err);
}

int mspinel_wifi_ap_on(void) { return ap_on; }

int mspinel_wifi_ap_stations(void) {
  if (!ap_on) return 0;
  int n = 0;
  cyw43_wifi_ap_get_max_stas(&cyw43_state, &n);
  if (n < 1 || n > 32) return 0;
  uint8_t macs[32 * 6];
  cyw43_wifi_ap_get_stas(&cyw43_state, &n, macs);
  return n;
}

#else

#include "../../no_wifi.h"

int mspinel_net_up(int i) { return 0; }
void mspinel_net_address(int i, int figure, unsigned char address[4]) {}
int mspinel_net_dhcp_supplied(int i) { return 0; }

#endif

int mspinel_eth_start(void) { return mspinel_fail(-1, "the board has no Ethernet"); }
