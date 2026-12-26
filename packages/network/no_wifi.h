/* The Wi-Fi part of a port's network.c, for a chip or a board without it */
#include "mspinel_err.h"
#include "mspinel_network.h"

int mspinel_wifi_port_init(const char *country) {
  (void)country;
  return mspinel_fail(-1, "the board has no Wi-Fi");
}
/* never called: Wi-Fi did not start */
int mspinel_wifi_join(const char *ssid, const char *password, int auth) {
  (void)ssid, (void)password, (void)auth;
  return mspinel_fail(-1, "the board has no Wi-Fi");
}
int mspinel_wifi_station(void) { return MSPINEL_STATION_DOWN; }
void mspinel_wifi_leave(void) {}
int mspinel_wifi_disconnect(void) { return 0; }
int mspinel_wifi_start_ap(const char *ssid, const char *password, int channel, int max_connections) {
  (void)ssid, (void)password, (void)channel, (void)max_connections;
  return mspinel_fail(-1, "the board has no Wi-Fi");
}
int mspinel_wifi_ap_max(void) { return 1; }
int mspinel_wifi_stop_ap(void) { return 0; }
int mspinel_wifi_ap_on(void) { return 0; }
int mspinel_wifi_ap_stations(void) { return 0; }
