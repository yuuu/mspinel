/* mspinel_network.h on ESP-IDF: the Wi-Fi station and access point
   (esp_wifi) and, under QEMU, the OpenCores Ethernet it attaches
   (CONFIG_ETH_USE_OPENETH). How they stand is kept by the event handlers,
   on the event loop's task. */
#include <stdbool.h>
#include <string.h>
#include "sdkconfig.h"
#include "soc/soc_caps.h"
#include "esp_err.h"
#include "esp_event.h"
#include "esp_log.h"
#include "esp_netif.h"
#include "mspinel_err.h"
#include "mspinel_network.h"
#include "mspinel_os.h"
#if SOC_WIFI_SUPPORTED
#include "esp_wifi.h"
#include "nvs_flash.h"
#endif
#if CONFIG_ETH_USE_OPENETH
#include "esp_eth.h"
#endif

#define INTERFACES 3

static esp_netif_t *netifs[INTERFACES];
static volatile bool up[INTERFACES];

static int result(esp_err_t err) { return err == ESP_OK ? 0 : mspinel_fail(-1, "%s", mspinel_err_name(err)); }

/* the netif layer and the default event loop */
static esp_err_t net_init(void) {
  esp_err_t err = esp_netif_init();
  if (err != ESP_OK) return err;
  err = esp_event_loop_create_default();
  return err == ESP_ERR_INVALID_STATE ? ESP_OK : err; /* there is one */
}

int mspinel_net_up(int i) { return i >= 0 && i < INTERFACES && up[i]; }

void mspinel_net_address(int i, int figure, unsigned char address[4]) {
  esp_netif_ip_info_t info;
  if (esp_netif_get_ip_info(netifs[i], &info) != ESP_OK) return;
  memcpy(address,
         figure == MSPINEL_NET_NETMASK       ? &info.netmask
             : figure == MSPINEL_NET_GATEWAY ? &info.gw
                                             : &info.ip,
         4);
}

int mspinel_net_dhcp_supplied(int i) {
  esp_netif_dhcp_status_t st;
  if (!mspinel_net_up(i)) return 0;
  return esp_netif_dhcpc_get_status(netifs[i], &st) == ESP_OK && st == ESP_NETIF_DHCP_STARTED;
}

/* ---- Wi-Fi: the station and the access point ---- */

#if SOC_WIFI_SUPPORTED

/* The driver runs while the station or the access point is on (sta_on,
   ap_on): its mode is the two together, and it stops when both are off. */
static bool wifi_started, sta_on, ap_on;
static volatile int station;

/* Reasons that another try will not change. Anything else (the AP not
   heard in a scan, a beacon timeout) is worth one. */
static bool refused(int reason) {
  switch (reason) {
  case WIFI_REASON_AUTH_FAIL:
  case WIFI_REASON_4WAY_HANDSHAKE_TIMEOUT:
  case WIFI_REASON_HANDSHAKE_TIMEOUT:
  case WIFI_REASON_NO_AP_FOUND_W_COMPATIBLE_SECURITY:
  case WIFI_REASON_NO_AP_FOUND_IN_AUTHMODE_THRESHOLD:
  case WIFI_REASON_NO_AP_FOUND_IN_RSSI_THRESHOLD: return true;
  default: return false;
  }
}

static void wifi_event(void *arg, esp_event_base_t base, int32_t id, void *data) {
  (void)arg;
  if (base == IP_EVENT) {
    if (id != IP_EVENT_STA_GOT_IP && id != IP_EVENT_STA_LOST_IP) return;
    up[MSPINEL_NET_WIFI] = id == IP_EVENT_STA_GOT_IP;
    station = id == IP_EVENT_STA_GOT_IP ? MSPINEL_STATION_UP : MSPINEL_STATION_JOINED;
    return;
  }
  switch (id) {
  case WIFI_EVENT_AP_START: up[MSPINEL_NET_WIFI_AP] = true; break;
  case WIFI_EVENT_AP_STOP: up[MSPINEL_NET_WIFI_AP] = false; break;
  case WIFI_EVENT_STA_CONNECTED: station = MSPINEL_STATION_JOINED; break;
  case WIFI_EVENT_STA_DISCONNECTED: {
    int reason = ((wifi_event_sta_disconnected_t *)data)->reason;
    up[MSPINEL_NET_WIFI] = false;
    /* our own esp_wifi_disconnect, which a new join may have followed */
    if (reason == WIFI_REASON_ASSOC_LEAVE) station = MSPINEL_STATION_DOWN;
    else station = refused(reason) ? MSPINEL_STATION_REFUSED : MSPINEL_STATION_LOST;
    break;
  }
  default: break;
  }
}

/* The driver logs every step at INFO; keep its warnings. */
static void wifi_quiet(void) {
  static const char *const tags[] = {
    "wifi", "wifi_init", "phy_init", "pp", "net80211", "esp_netif_handlers",
  };
  for (size_t i = 0; i < sizeof tags / sizeof tags[0]; i++) esp_log_level_set(tags[i], ESP_LOG_WARN);
}

/* NVS keeps the PHY's calibration and the driver's settings. */
static esp_err_t nvs_init(void) {
  esp_err_t err = nvs_flash_init();
  if (err == ESP_ERR_NVS_NO_FREE_PAGES || err == ESP_ERR_NVS_NEW_VERSION_FOUND) {
    err = nvs_flash_erase();
    if (err == ESP_OK) err = nvs_flash_init();
  }
  return err;
}

int mspinel_wifi_port_init(const char *country) {
  wifi_quiet();
  wifi_init_config_t cfg = WIFI_INIT_CONFIG_DEFAULT();
  esp_err_t err = nvs_init();
  if (err == ESP_OK) err = net_init();
  if (err == ESP_OK) err = esp_wifi_init(&cfg);
  if (err == ESP_OK) err = esp_event_handler_register(WIFI_EVENT, ESP_EVENT_ANY_ID, wifi_event, NULL);
  if (err == ESP_OK) err = esp_event_handler_register(IP_EVENT, ESP_EVENT_ANY_ID, wifi_event, NULL);
  if (err == ESP_OK) err = esp_wifi_set_storage(WIFI_STORAGE_RAM);
  if (err == ESP_OK && country) err = esp_wifi_set_country_code(country, true);
  return result(err);
}

/* Turns the station and the access point on or off: creates its netif the
   first time, sets the driver's mode to what is on, and stops the driver
   when nothing is. */
static esp_err_t wifi_switch(bool sta, bool ap) {
  esp_err_t err;
  if (sta && !netifs[MSPINEL_NET_WIFI] && !(netifs[MSPINEL_NET_WIFI] = esp_netif_create_default_wifi_sta()))
    return ESP_FAIL;
  if (ap && !netifs[MSPINEL_NET_WIFI_AP] && !(netifs[MSPINEL_NET_WIFI_AP] = esp_netif_create_default_wifi_ap()))
    return ESP_FAIL;
  if (!sta && !ap) {
    if (wifi_started && (err = esp_wifi_stop()) != ESP_OK) return err;
    wifi_started = false;
  } else {
    wifi_mode_t mode = sta && ap ? WIFI_MODE_APSTA : sta ? WIFI_MODE_STA : WIFI_MODE_AP;
    if ((err = esp_wifi_set_mode(mode)) != ESP_OK) return err;
  }
  sta_on = sta;
  ap_on = ap;
  if (!sta) {
    up[MSPINEL_NET_WIFI] = false;
    station = MSPINEL_STATION_DOWN;
  }
  if (!ap) up[MSPINEL_NET_WIFI_AP] = false;
  return ESP_OK;
}

static esp_err_t wifi_start(void) {
  if (wifi_started) return ESP_OK;
  esp_err_t err = esp_wifi_start();
  if (err == ESP_OK) wifi_started = true;
  return err;
}

int mspinel_wifi_join(const char *ssid, const char *password, int auth) {
  static const wifi_auth_mode_t auths[] = {
    [MSPINEL_WIFI_OPEN] = WIFI_AUTH_OPEN,     [MSPINEL_WIFI_WPA] = WIFI_AUTH_WPA_PSK,
    [MSPINEL_WIFI_WPA2] = WIFI_AUTH_WPA2_PSK, [MSPINEL_WIFI_WPA_WPA2] = WIFI_AUTH_WPA_WPA2_PSK,
    [MSPINEL_WIFI_WPA3] = WIFI_AUTH_WPA3_PSK,
  };
  if (auth < MSPINEL_WIFI_OPEN || auth > MSPINEL_WIFI_WPA3) return mspinel_fail(-1, "no such security: %d", auth);
  esp_err_t err = ESP_OK;
  if (!sta_on) err = wifi_switch(true, ap_on);
  else if (station == MSPINEL_STATION_JOINED || station == MSPINEL_STATION_UP) esp_wifi_disconnect();
  if (err != ESP_OK) return result(err);
  wifi_config_t conf = { 0 };
  /* both fields hold their longest without a NUL */
  memcpy(conf.sta.ssid, ssid, strlen(ssid));
  memcpy(conf.sta.password, password, strlen(password));
  conf.sta.threshold.authmode = auths[auth]; /* the weakest it may offer */
  conf.sta.pmf_cfg.capable = true;
  station = MSPINEL_STATION_DOWN;
  up[MSPINEL_NET_WIFI] = false;
  err = esp_wifi_set_config(WIFI_IF_STA, &conf);
  if (err == ESP_OK) err = wifi_start();
  if (err == ESP_OK) err = esp_wifi_connect();
  return result(err);
}

int mspinel_wifi_station(void) { return sta_on ? station : MSPINEL_STATION_DOWN; }

void mspinel_wifi_leave(void) { esp_wifi_disconnect(); }

int mspinel_wifi_disconnect(void) {
  if (!sta_on) return 0;
  esp_wifi_disconnect();
  return result(wifi_switch(false, ap_on));
}

int mspinel_wifi_ap_max(void) { return 10; }

int mspinel_wifi_start_ap(const char *ssid, const char *password, int channel, int max_connections) {
  esp_err_t err = ap_on ? ESP_OK : wifi_switch(sta_on, true);
  if (err != ESP_OK) return result(err);
  wifi_config_t conf = { 0 };
  memcpy(conf.ap.ssid, ssid, strlen(ssid));
  conf.ap.ssid_len = (uint8_t)strlen(ssid);
  memcpy(conf.ap.password, password, strlen(password));
  conf.ap.authmode = *password ? WIFI_AUTH_WPA2_PSK : WIFI_AUTH_OPEN;
  conf.ap.channel = (uint8_t)channel;
  conf.ap.max_connection = (uint8_t)max_connections;
  conf.ap.pmf_cfg.capable = true;
  err = esp_wifi_set_config(WIFI_IF_AP, &conf);
  if (err == ESP_OK) err = wifi_start();
  if (err != ESP_OK) return result(err);
  for (int ms = 0; ms < 1000 && !up[MSPINEL_NET_WIFI_AP]; ms += 20) mspinel_os_sleep_ms(20);
  return up[MSPINEL_NET_WIFI_AP] ? 0 : result(ESP_ERR_TIMEOUT);
}

int mspinel_wifi_stop_ap(void) { return ap_on ? result(wifi_switch(sta_on, false)) : 0; }

int mspinel_wifi_ap_on(void) { return ap_on; }

int mspinel_wifi_ap_stations(void) {
  wifi_sta_list_t list;
  if (!ap_on || !wifi_started || esp_wifi_ap_get_sta_list(&list) != ESP_OK) return 0;
  return list.num;
}

#else

#include "../../no_wifi.h"

#endif

/* ---- QEMU's OpenCores Ethernet ---- */

#if CONFIG_ETH_USE_OPENETH

static void eth_event(void *arg, esp_event_base_t base, int32_t id, void *data) {
  (void)arg;
  (void)data;
  if (base == IP_EVENT && id == IP_EVENT_ETH_GOT_IP) up[MSPINEL_NET_ETHERNET] = true;
  else if (base == IP_EVENT && id == IP_EVENT_ETH_LOST_IP) up[MSPINEL_NET_ETHERNET] = false;
  else if (base == ETH_EVENT && id == ETHERNET_EVENT_DISCONNECTED) up[MSPINEL_NET_ETHERNET] = false;
}

int mspinel_eth_start(void) {
  static bool started;
  if (started) return 0;
  esp_err_t err = net_init();
  if (err != ESP_OK) return result(err);
  esp_netif_config_t netif_conf = ESP_NETIF_DEFAULT_ETH();
  eth_mac_config_t mac_conf = ETH_MAC_DEFAULT_CONFIG();
  eth_phy_config_t phy_conf = ETH_PHY_DEFAULT_CONFIG();
  phy_conf.autonego_timeout_ms = 100;
  esp_netif_t *netif = netifs[MSPINEL_NET_ETHERNET] = esp_netif_new(&netif_conf);
  esp_eth_mac_t *mac = esp_eth_mac_new_openeth(&mac_conf);
  esp_eth_phy_t *phy = esp_eth_phy_new_generic(&phy_conf);
  if (!netif || !mac || !phy) return result(ESP_FAIL);
  esp_eth_config_t conf = ETH_DEFAULT_CONFIG(mac, phy);
  esp_eth_handle_t eth;
  err = esp_eth_driver_install(&conf, &eth);
  if (err == ESP_OK) err = esp_netif_attach(netif, esp_eth_new_netif_glue(eth));
  if (err == ESP_OK) err = esp_event_handler_register(IP_EVENT, ESP_EVENT_ANY_ID, eth_event, NULL);
  if (err == ESP_OK) err = esp_event_handler_register(ETH_EVENT, ESP_EVENT_ANY_ID, eth_event, NULL);
  if (err == ESP_OK) err = esp_eth_start(eth);
  started = err == ESP_OK;
  return result(err);
}

#else

int mspinel_eth_start(void) { return mspinel_fail(-1, "the board has no Ethernet"); }

#endif
