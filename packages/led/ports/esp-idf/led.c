/* mspinel_led.h on ESP-IDF: an ESP32's radio has no pins of its own */
#include "mspinel_err.h"
#include "mspinel_led.h"

int mspinel_led_radio_put(int on) {
  (void)on;
  return mspinel_fail(-1, "the board has no Wi-Fi chip");
}
