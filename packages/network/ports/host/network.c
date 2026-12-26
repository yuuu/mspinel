/* mspinel_network.h for the host tests: a radio that plays the station
   states stub_wifi_script gives it, a digit a look, the last one staying. */
#include <string.h>
#include "mspinel_err.h"
#include "mspinel_network.h"
#include "stub.h"

static char script[64] = "0";
static int at, joins, leaves, last_auth, fail_init, ap_args[2], ap_running;
static char last_ssid[33], last_password[65];

static int state(void) { return script[at] - '0'; }

int mspinel_wifi_port_init(const char *country) {
  (void)country;
  int fail = fail_init;
  fail_init = 0;
  return fail ? mspinel_fail(-1, "the board has no Wi-Fi") : 0;
}

int mspinel_wifi_join(const char *ssid, const char *password, int auth) {
  joins++;
  strcpy(last_ssid, ssid);
  strcpy(last_password, password);
  last_auth = auth;
  return 0;
}

int mspinel_wifi_station(void) {
  int s = state();
  if (script[at + 1]) at++;
  return s;
}
void mspinel_wifi_leave(void) { leaves++; }
int mspinel_wifi_disconnect(void) {
  strcpy(script, "0");
  at = 0;
  return 0;
}

int mspinel_wifi_start_ap(const char *ssid, const char *password, int channel, int max_connections) {
  strcpy(last_ssid, ssid);
  strcpy(last_password, password);
  ap_args[0] = channel;
  ap_args[1] = max_connections;
  ap_running = 1;
  return 0;
}
int mspinel_wifi_ap_max(void) { return 8; }
int mspinel_wifi_stop_ap(void) { return ap_running = 0; }
int mspinel_wifi_ap_on(void) { return ap_running; }
int mspinel_wifi_ap_stations(void) { return 0; }

int mspinel_eth_start(void) { return mspinel_fail(-1, "the board has no Ethernet"); }

int mspinel_net_up(int interface) {
  return interface == MSPINEL_NET_WIFI ? state() == MSPINEL_STATION_UP : interface == MSPINEL_NET_WIFI_AP && ap_running;
}
void mspinel_net_address(int interface, int figure, unsigned char address[4]) {
  (void)interface;
  memcpy(address,
         figure == MSPINEL_NET_NETMASK       ? "\xff\xff\xff\x00"
             : figure == MSPINEL_NET_GATEWAY ? "\x0a\x00\x02\x02"
                                             : "\x0a\x00\x02\x0f",
         4);
}
int mspinel_net_dhcp_supplied(int interface) { return mspinel_net_up(interface); }

/* test-only */
void stub_wifi_script(const char *states) {
  strcpy(script, states);
  at = joins = leaves = 0;
}
void stub_wifi_fail_init(void) { fail_init = 1; }
int stub_wifi_joins(void) { return joins; }
int stub_wifi_leaves(void) { return leaves; }
int stub_wifi_auth(void) { return last_auth; }
const char *stub_wifi_ssid(void) { return last_ssid; }
const char *stub_wifi_password(void) { return last_password; }
int stub_wifi_ap_arg(int i) { return ap_args[i]; }
