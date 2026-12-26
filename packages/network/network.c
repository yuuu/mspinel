/* mspinel_network.h: starting, and waiting for an address, which is the same
   on every port */
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <time.h>
#include "mspinel_err.h"
#include "mspinel_network.h"
#include "mspinel_os.h"
#include "mspinel_vm.h"

#define POLL_MS  50
#define RETRY_MS 200

static int64_t now_ms(void) {
  struct timespec ts;
  clock_gettime(CLOCK_MONOTONIC, &ts);
  return (int64_t)ts.tv_sec * 1000 + ts.tv_nsec / 1000000;
}

/* ---- Wi-Fi ---- */

static volatile enum { OFF, STARTING, READY } wifi;

int mspinel_wifi_initialized(void) { return wifi == READY; }

int mspinel_wifi_init(const char *country) {
  if (country && strlen(country) != 2) return mspinel_fail(-1, "a country is two letters");
  mspinel_os_lock();
  int was = wifi;
  if (was == OFF) wifi = STARTING;
  mspinel_os_unlock();
  if (was == OFF) {
    int err = mspinel_wifi_port_init(country);
    wifi = err == 0 ? READY : OFF; /* another call tries again */
    return err;
  }
  while (wifi == STARTING) mspinel_os_sleep_ms(10); /* another program is at it */
  return wifi == READY ? 0 : mspinel_fail(-1, "Wi-Fi could not be started");
}

int mspinel_wifi_connect(const char *ssid, const char *password, int auth, int timeout_ms) {
  if (wifi != READY) return mspinel_fail(-1, "Wi-Fi is not started");
  if (!ssid || !*ssid || strlen(ssid) > 32) return mspinel_fail(-1, "the SSID must be 1 to 32 bytes");
  if (!password) password = "";
  if (strlen(password) > 64) return mspinel_fail(-1, "the password is longer than 64 characters");
  if (!*password) auth = MSPINEL_WIFI_OPEN;
  int64_t end = now_ms() + timeout_ms;
  int err = mspinel_wifi_join(ssid, password, auth);
  while (err == 0) {
    int station = mspinel_wifi_station();
    if (station == MSPINEL_STATION_UP) return 0;
    if (station == MSPINEL_STATION_REFUSED) return MSPINEL_NET_REFUSED;
    if (now_ms() >= end) {
      mspinel_wifi_leave();
      return MSPINEL_NET_TIMED_OUT;
    }
    if (station == MSPINEL_STATION_LOST) {
      mspinel_os_sleep_ms(RETRY_MS);
      err = mspinel_wifi_join(ssid, password, auth);
    } else {
      mspinel_os_sleep_ms(POLL_MS);
    }
  }
  return err;
}

int mspinel_wifi_link_status(void) {
  if (wifi != READY) return 5;
  switch (mspinel_wifi_station()) {
  case MSPINEL_STATION_UP: return 3;
  case MSPINEL_STATION_JOINED: return 2;
  default: return 0;
  }
}

/* ---- the wired interface ---- */

int mspinel_eth_connect(int timeout_ms) {
  int err = mspinel_eth_start();
  if (err != 0) return err;
  for (int64_t end = now_ms() + timeout_ms; !mspinel_net_up(MSPINEL_NET_ETHERNET);) {
    if (now_ms() >= end) return MSPINEL_NET_TIMED_OUT;
    mspinel_os_sleep_ms(POLL_MS);
  }
  return 0;
}

/* ---- addresses ---- */

const char *mspinel_net_ipv4(int interface, int figure) {
  static const char key;
  char *text = mspinel_vm_local(&key, 16, NULL); /* the calling program's */
  if (!text || !mspinel_net_up(interface)) return "";
  unsigned char a[4] = { 0 };
  mspinel_net_address(interface, figure, a);
  snprintf(text, 16, "%d.%d.%d.%d", a[0], a[1], a[2], a[3]);
  return text;
}
