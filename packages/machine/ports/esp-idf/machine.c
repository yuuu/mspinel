/* mspinel_machine.h on ESP-IDF */
#include <stdio.h>
#include "esp_mac.h"
#include "esp_system.h"
#include "mspinel_machine.h"

void mspinel_machine_reset(void) {
  fflush(stdout);
  esp_restart();
}

/* the MAC address burnt into the chip, 12 digits */
const char *mspinel_machine_unique_id(void) {
  static char id[2 * 6 + 1]; /* the same for every program */
  uint8_t mac[8] = { 0 };    /* a chip with 802.15.4 has 8 bytes */
  esp_efuse_mac_get_default(mac);
  snprintf(id, sizeof id, "%02X%02X%02X%02X%02X%02X", mac[0], mac[1], mac[2], mac[3], mac[4], mac[5]);
  return id;
}
