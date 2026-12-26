/* mspinel_led.h's LED behind the Wi-Fi chip, as a Pico 2 W has it */
#include "pico.h"
#include "radio.h"
#include "mspinel_err.h"
#include "mspinel_led.h"
#if MSPINEL_HAS_WIFI
#include "cyw43.h"
#endif

int mspinel_led_radio_put(int on) {
#if MSPINEL_HAS_WIFI && defined(CYW43_WL_GPIO_LED_PIN)
  int err = mspinel_radio_init();
  if (err != PICO_OK) return mspinel_fail(err, "%s", mspinel_err_name(err));
  cyw43_gpio_set(&cyw43_state, CYW43_WL_GPIO_LED_PIN, on != 0);
  return PICO_OK;
#else
  (void)on;
  return mspinel_fail(PICO_ERROR_NOT_FOUND, "the board has no Wi-Fi chip");
#endif
}
