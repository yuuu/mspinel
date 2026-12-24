/* Wi-Fi on the CYW43439 of a Pico 2 W: the station and the access point.
   The station is brought up until DHCP gives it an address; the access
   point has its own (192.168.4.1) and hands out addresses (dhcp.c). After
   that lwIP carries the sockets of Spinel's `require "socket"`, which
   needs nothing from this package. The Ruby half is network.rb.

   Results are the SDK's codes (rpspinel_err.h), or for a connect 0 (an
   address), 1 (the network refused us: a wrong password) and 2 (the time
   ran out). A board without the chip answers PICO_ERROR_NOT_FOUND. */
#include <stdio.h>
#include <string.h>
#include "pico.h"
#include "radio.h"
#include "rpspinel_err.h"
#include "rpspinel_vm.h"

/* network.rb names them by these numbers, the driver's own */
enum { IF_WIFI = 0, IF_WIFI_AP = 1 };
enum { REFUSED = 1, TIMED_OUT = 2 };

#if RPSPINEL_HAS_WIFI
#include "cyw43.h"
#include "cyw43_country.h"
#include "lwip/dhcp.h"
#include "lwip/netif.h"
#include "lwip/tcpip.h"
#include "lwip/udp.h"
#include "pico/time.h"
#include "FreeRTOS.h"
#include "task.h"
#include "dhcp.h"

static uint32_t country = CYW43_COUNTRY_WORLDWIDE;
static bool initialized, sta_on, ap_on;

int rpspinel_wifi_auth_open(void) { return CYW43_AUTH_OPEN; }
int rpspinel_wifi_auth_wpa_psk(void) { return CYW43_AUTH_WPA_TKIP_PSK; }
int rpspinel_wifi_auth_wpa2_psk(void) { return CYW43_AUTH_WPA2_AES_PSK; }
int rpspinel_wifi_auth_wpa_wpa2_psk(void) { return CYW43_AUTH_WPA2_MIXED_PSK; }
int rpspinel_wifi_auth_wpa3_psk(void) { return CYW43_AUTH_WPA3_SAE_AES_PSK; }

int rpspinel_net_up(int ifc) { return initialized && cyw43_tcpip_link_status(&cyw43_state, ifc) == CYW43_LINK_UP; }

/* address, netmask or gateway (which 0, 1, 2) of an interface with an
   address; "" otherwise */
const char *rpspinel_net_ipv4(int ifc, int which) {
  static const char key;
  char *buf = rpspinel_vm_local(&key, 16, NULL); /* the calling program's */
  if (!buf) return "";
  buf[0] = '\0';
  if (!rpspinel_net_up(ifc)) return buf;
  struct netif *n = &cyw43_state.netif[ifc];
  const ip4_addr_t *a = which == 1 ? netif_ip4_netmask(n) : which == 2 ? netif_ip4_gw(n) : netif_ip4_addr(n);
  return ip4addr_ntoa_r(a, buf, 16);
}

int rpspinel_net_dhcp_supplied(int ifc) {
  if (ifc != IF_WIFI || !rpspinel_net_up(ifc)) return 0;
  LOCK_TCPIP_CORE();
  int supplied = dhcp_supplied_address(&cyw43_state.netif[ifc]);
  UNLOCK_TCPIP_CORE();
  return supplied;
}

/* code: a two-letter code, or NULL for the channels allowed everywhere */
int rpspinel_wifi_init(const char *code) {
  if (initialized) return PICO_OK;
  if (code && strlen(code) != 2) return PICO_ERROR_INVALID_ARG;
  int err = rpspinel_radio_init();
  if (err != PICO_OK) return err;
  if (code) country = CYW43_COUNTRY(code[0], code[1], 0);
  initialized = true;
  return PICO_OK;
}

int rpspinel_wifi_initialized(void) { return initialized; }

static int join(const char *ssid, const char *password, uint32_t auth) {
  size_t n = password ? strlen(password) : 0;
  return cyw43_wifi_join(&cyw43_state, strlen(ssid), (const uint8_t *)ssid, n, (const uint8_t *)password,
                         n ? auth : CYW43_AUTH_OPEN, NULL, CYW43_CHANNEL_NONE);
}

/* Joins ssid and waits for DHCP's address. A network not heard, or lost
   while joining, is tried again until the time runs out. */
int rpspinel_wifi_connect(const char *ssid, const char *password, int auth, int timeout_ms) {
  if (!initialized) return PICO_ERROR_INVALID_STATE;
  if (!ssid || !*ssid || strlen(ssid) > 32 || (password && strlen(password) > 64)) return PICO_ERROR_INVALID_ARG;
  absolute_time_t end = make_timeout_time_ms((uint32_t)timeout_ms);
  if (sta_on) cyw43_wifi_leave(&cyw43_state, IF_WIFI);
  else cyw43_wifi_set_up(&cyw43_state, IF_WIFI, true, country);
  sta_on = true;
  if (join(ssid, password, (uint32_t)auth) != 0) return PICO_ERROR_CONNECT_FAILED;
  while (!time_reached(end)) {
    int status = cyw43_tcpip_link_status(&cyw43_state, IF_WIFI);
    if (status == CYW43_LINK_UP) return PICO_OK;
    if (status == CYW43_LINK_BADAUTH) return REFUSED;
    if (status == CYW43_LINK_NONET || status == CYW43_LINK_FAIL) {
      vTaskDelay(pdMS_TO_TICKS(200));
      if (join(ssid, password, (uint32_t)auth) != 0) return PICO_ERROR_CONNECT_FAILED;
    }
    vTaskDelay(pdMS_TO_TICKS(50));
  }
  cyw43_wifi_leave(&cyw43_state, IF_WIFI);
  return TIMED_OUT;
}

/* Leaves the network; the access point, if on, stays up */
int rpspinel_wifi_disconnect(void) {
  if (!sta_on) return PICO_OK;
  cyw43_wifi_leave(&cyw43_state, IF_WIFI);
  CYW43_THREAD_ENTER
  cyw43_cb_tcpip_deinit(&cyw43_state, IF_WIFI);
  cyw43_state.itf_state &= (uint8_t)~(1 << IF_WIFI);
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
  udp_sendto_if(pcb, out, IP_ADDR_BROADCAST, port, &cyw43_state.netif[IF_WIFI_AP]);
  pbuf_free(out);
}

static int start_dhcp(int leases) {
  struct netif *n = &cyw43_state.netif[IF_WIFI_AP];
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

/* Stops the access point; the station, if on, stays joined */
int rpspinel_wifi_stop_ap(void) {
  if (!ap_on) return PICO_OK;
  LOCK_TCPIP_CORE();
  if (dhcp_pcb) udp_remove(dhcp_pcb);
  dhcp_pcb = NULL;
  UNLOCK_TCPIP_CORE();
  cyw43_wifi_set_up(&cyw43_state, IF_WIFI_AP, false, country);
  CYW43_THREAD_ENTER
  cyw43_cb_tcpip_deinit(&cyw43_state, IF_WIFI_AP);
  cyw43_state.itf_state &= (uint8_t)~(1 << IF_WIFI_AP);
  CYW43_THREAD_EXIT
  /* the driver's default route went to the access point as it came up */
  if (sta_on) {
    LOCK_TCPIP_CORE();
    netif_set_default(&cyw43_state.netif[IF_WIFI]);
    UNLOCK_TCPIP_CORE();
  }
  ap_on = false;
  return PICO_OK;
}

/* Starts the access point (192.168.4.1), afresh when one is up. password
   "" makes it open; otherwise it takes WPA2 (8 to 63 characters). channel
   1 to 13; with the station joined to a network the chip, which has one
   radio, stays on that network's. leases: how many stations get an
   address. */
int rpspinel_wifi_start_ap(const char *ssid, const char *password, int channel, int leases) {
  if (!initialized) return PICO_ERROR_INVALID_STATE;
  size_t n = password ? strlen(password) : 0;
  if (!ssid || !*ssid || strlen(ssid) > 32 || (n != 0 && (n < 8 || n > 63))) return PICO_ERROR_INVALID_ARG;
  if (channel < 1 || channel > 13 || leases < 1 || leases > DHCP_LEASES) return PICO_ERROR_INVALID_ARG;
  rpspinel_wifi_stop_ap();
  cyw43_wifi_ap_set_ssid(&cyw43_state, strlen(ssid), (const uint8_t *)ssid);
  cyw43_wifi_ap_set_password(&cyw43_state, n, (const uint8_t *)(n ? password : ""));
  cyw43_wifi_ap_set_auth(&cyw43_state, n ? CYW43_AUTH_WPA2_AES_PSK : CYW43_AUTH_OPEN);
  cyw43_wifi_ap_set_channel(&cyw43_state, (uint32_t)channel);
  cyw43_wifi_set_up(&cyw43_state, IF_WIFI_AP, true, country);
  ap_on = true;
  if (sta_on) {
    LOCK_TCPIP_CORE();
    netif_set_default(&cyw43_state.netif[IF_WIFI]);
    UNLOCK_TCPIP_CORE();
  }
  for (int ms = 0; ms < 3000 && !rpspinel_net_up(IF_WIFI_AP); ms += 20) vTaskDelay(pdMS_TO_TICKS(20));
  int err = rpspinel_net_up(IF_WIFI_AP) ? start_dhcp(leases) : PICO_ERROR_TIMEOUT;
  if (err != PICO_OK) rpspinel_wifi_stop_ap();
  return err;
}

int rpspinel_wifi_ap_on(void) { return ap_on; }

/* how many stations have joined the access point */
int rpspinel_wifi_ap_stations(void) {
  if (!ap_on) return 0;
  int n = 0;
  cyw43_wifi_ap_get_max_stas(&cyw43_state, &n);
  if (n < 1 || n > 32) return 0;
  uint8_t macs[32 * 6];
  cyw43_wifi_ap_get_stas(&cyw43_state, &n, macs);
  return n;
}

/* PicoRuby's link states: 0 down, 2 joined without an address, 3 up, 5 no
   Wi-Fi */
int rpspinel_wifi_link_status(void) {
  if (!initialized) return 5;
  if (rpspinel_net_up(IF_WIFI)) return 3;
  int status = cyw43_tcpip_link_status(&cyw43_state, IF_WIFI);
  return sta_on && (status == CYW43_LINK_JOIN || status == CYW43_LINK_NOIP) ? 2 : 0;
}

#else /* a board without the chip */

int rpspinel_wifi_auth_open(void) { return 0; }
int rpspinel_wifi_auth_wpa_psk(void) { return 1; }
int rpspinel_wifi_auth_wpa2_psk(void) { return 2; }
int rpspinel_wifi_auth_wpa_wpa2_psk(void) { return 3; }
int rpspinel_wifi_auth_wpa3_psk(void) { return 4; }
int rpspinel_net_up(int ifc) { return 0; }
const char *rpspinel_net_ipv4(int ifc, int which) { return ""; }
int rpspinel_net_dhcp_supplied(int ifc) { return 0; }
int rpspinel_wifi_init(const char *code) { return PICO_ERROR_NOT_FOUND; }
int rpspinel_wifi_initialized(void) { return 0; }
int rpspinel_wifi_connect(const char *ssid, const char *password, int auth, int ms) { return PICO_ERROR_NOT_FOUND; }
int rpspinel_wifi_disconnect(void) { return PICO_OK; }
int rpspinel_wifi_start_ap(const char *ssid, const char *pw, int ch, int n) { return PICO_ERROR_NOT_FOUND; }
int rpspinel_wifi_stop_ap(void) { return PICO_OK; }
int rpspinel_wifi_ap_on(void) { return 0; }
int rpspinel_wifi_ap_stations(void) { return 0; }
int rpspinel_wifi_link_status(void) { return 5; }

#endif
