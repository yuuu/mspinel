/* mspinel_gpio.h on ESP-IDF */
#include "driver/gpio.h"
#include "mspinel_gpio.h"

/* gpio_reset_pin leaves the pull-up on, so the pull mode is always set:
   a pin given no pull floats. */
int mspinel_gpio_setup(int pin, int mode, int pull) {
  static const gpio_mode_t modes[] = {
    [MSPINEL_GPIO_IN] = GPIO_MODE_INPUT,
    [MSPINEL_GPIO_OUT] = GPIO_MODE_OUTPUT,
    [MSPINEL_GPIO_IN_OUT] = GPIO_MODE_INPUT_OUTPUT,
  };
  static const gpio_pull_mode_t pulls[] = {
    [MSPINEL_GPIO_PULL_NONE] = GPIO_FLOATING,
    [MSPINEL_GPIO_PULL_UP] = GPIO_PULLUP_ONLY,
    [MSPINEL_GPIO_PULL_DOWN] = GPIO_PULLDOWN_ONLY,
  };
  if (mode < MSPINEL_GPIO_IN || mode > MSPINEL_GPIO_IN_OUT || pull < MSPINEL_GPIO_PULL_NONE ||
      pull > MSPINEL_GPIO_PULL_DOWN)
    return ESP_ERR_INVALID_ARG;
  esp_err_t err = gpio_reset_pin((gpio_num_t)pin);
  if (err != ESP_OK) return err;
  err = gpio_set_direction((gpio_num_t)pin, modes[mode]);
  if (err != ESP_OK) return err;
  return gpio_set_pull_mode((gpio_num_t)pin, pulls[pull]);
}

int mspinel_gpio_write(int pin, int level) { return gpio_set_level((gpio_num_t)pin, (uint32_t)level); }

int mspinel_gpio_read(int pin) { return gpio_get_level((gpio_num_t)pin); }
