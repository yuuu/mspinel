/* The board's own LED: a GPIO on most boards, one of the Wi-Fi chip's pins
   on a Pico 2 W. */
#include "pico.h"
#include "hardware/gpio.h"
#include "radio.h"
#include "rpspinel_err.h"
#if RPSPINEL_HAS_WIFI
#include "cyw43.h"
#endif

#if defined(PICO_DEFAULT_LED_PIN)
#ifndef PICO_DEFAULT_LED_PIN_INVERTED
#define PICO_DEFAULT_LED_PIN_INVERTED 0
#endif

int rpspinel_led_init(void) {
  static bool done;
  if (done) return PICO_OK;
  gpio_init(PICO_DEFAULT_LED_PIN);
  gpio_put(PICO_DEFAULT_LED_PIN, PICO_DEFAULT_LED_PIN_INVERTED);
  gpio_set_dir(PICO_DEFAULT_LED_PIN, true);
  done = true;
  return PICO_OK;
}
void rpspinel_led_put(int on) { gpio_put(PICO_DEFAULT_LED_PIN, (on != 0) != PICO_DEFAULT_LED_PIN_INVERTED); }

#elif RPSPINEL_HAS_WIFI && defined(CYW43_WL_GPIO_LED_PIN)

int rpspinel_led_init(void) { return rpspinel_radio_init(); }
void rpspinel_led_put(int on) { cyw43_gpio_set(&cyw43_state, CYW43_WL_GPIO_LED_PIN, on != 0); }

#else

int rpspinel_led_init(void) { return PICO_ERROR_NOT_FOUND; }
void rpspinel_led_put(int on) { (void)on; }

#endif
