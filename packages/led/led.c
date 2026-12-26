/* mspinel_led.h: an LED on a GPIO, and which kind the board has */
#include <stdbool.h>
#include "mspinel_err.h"
#include "mspinel_gpio.h"
#include "mspinel_led.h"

int mspinel_led_put(int pin, int lit_level, int on) {
  /* the board's one LED, so one for every program */
  static bool ready;
  if (pin == MSPINEL_LED_ON_RADIO) return mspinel_led_radio_put(on);
  if (pin < 0) return mspinel_fail(-1, "the board has none");
  int err = ready ? 0 : mspinel_gpio_setup(pin, MSPINEL_GPIO_OUT, MSPINEL_GPIO_PULL_NONE);
  if (err == 0) err = mspinel_gpio_write(pin, on ? lit_level : !lit_level);
  if (err != 0) return mspinel_fail(err, "GPIO%d: %s", pin, mspinel_err_name(err));
  ready = true;
  return 0;
}
