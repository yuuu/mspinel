/* mspinel_led.h for the host tests, which have no Wi-Fi chip */
#include "mspinel_err.h"
#include "mspinel_led.h"

int mspinel_led_radio_put(int on) {
  (void)on;
  return mspinel_fail(-1, "the board has no Wi-Fi chip");
}
