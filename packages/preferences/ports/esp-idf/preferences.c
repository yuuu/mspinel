/* mspinel_preferences.h on ESP-IDF: the NVS (non-volatile storage) of the
   flash's "nvs" partition. Each call opens the namespace, does its one thing
   and closes it again, so nothing is held between calls and two VMs can use
   it at once. */
#include "nvs.h"
#include "nvs_flash.h"
#include "mspinel_err.h"
#include "mspinel_preferences.h"

static int result(esp_err_t err) {
  switch (err) {
  case ESP_OK: return 0;
  case ESP_ERR_NVS_NOT_FOUND: return MSPINEL_PREFS_NOT_FOUND;
  case ESP_ERR_NVS_NOT_ENOUGH_SPACE: return mspinel_fail(err, "the nvs partition is full");
  default: return mspinel_fail(err, "%s", mspinel_err_name(err));
  }
}

int mspinel_prefs_init(void) {
  esp_err_t err = nvs_flash_init();
  if (err == ESP_ERR_NVS_NO_FREE_PAGES || err == ESP_ERR_NVS_NEW_VERSION_FOUND) {
    err = nvs_flash_erase();
    if (err == ESP_OK) err = nvs_flash_init();
  }
  return result(err);
}

int mspinel_prefs_read(const char *ns, const char *key, char *value) {
  nvs_handle_t h;
  esp_err_t err = nvs_open(ns, NVS_READONLY, &h);
  if (err != ESP_OK) return result(err);
  size_t len = MSPINEL_PREFS_VALUE_MAX + 1;
  err = nvs_get_str(h, key, value, &len);
  nvs_close(h);
  return result(err);
}

int mspinel_prefs_write(const char *ns, const char *key, const char *value) {
  nvs_handle_t h;
  esp_err_t err = nvs_open(ns, NVS_READWRITE, &h);
  if (err != ESP_OK) return result(err);
  err = value ? nvs_set_str(h, key, value) : nvs_erase_key(h, key);
  if (!value && err == ESP_ERR_NVS_NOT_FOUND) err = ESP_OK;
  if (err == ESP_OK) err = nvs_commit(h);
  nvs_close(h);
  return result(err);
}
