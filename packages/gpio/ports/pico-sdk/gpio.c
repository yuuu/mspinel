/* mspinel_gpio.h on the Pico SDK */
#include "pico.h"
#include "hardware/gpio.h"
#include "hardware/sync.h"
#include "FreeRTOS.h"
#include "task.h"
#include "mspinel_gpio.h"

/* RP2350-E9: while a pad's input buffer is on, the pad leaks enough
   current above the low threshold to hold itself at about 2.2 V against
   its own pull-down, so a button released would still read high. The
   erratum's way around it: the buffer of a pin pulled down is off but for
   the moment of a read; one that is an output too is left as it is. One
   bit a pin. */
static volatile uint32_t gated[(NUM_BANK0_GPIOS + 31) / 32];

static bool valid(int pin) { return pin >= 0 && pin < NUM_BANK0_GPIOS; }

static void set_gated(int pin, bool on) {
  taskENTER_CRITICAL();
  if (on) gated[pin / 32] |= 1u << (pin % 32);
  else gated[pin / 32] &= ~(1u << (pin % 32));
  taskEXIT_CRITICAL();
}

int mspinel_gpio_setup(int pin, int mode, int pull) {
  if (!valid(pin) || mode < MSPINEL_GPIO_IN || mode > MSPINEL_GPIO_IN_OUT || pull < MSPINEL_GPIO_PULL_NONE ||
      pull > MSPINEL_GPIO_PULL_DOWN)
    return PICO_ERROR_INVALID_ARG;
  gpio_init((uint)pin);
  gpio_set_pulls((uint)pin, pull == MSPINEL_GPIO_PULL_UP, pull == MSPINEL_GPIO_PULL_DOWN);
  bool gate = mode == MSPINEL_GPIO_IN && pull == MSPINEL_GPIO_PULL_DOWN;
  set_gated(pin, gate);
  gpio_set_input_enabled((uint)pin, !gate);
  gpio_set_dir((uint)pin, (mode & MSPINEL_GPIO_OUT) != 0);
  return PICO_OK;
}

int mspinel_gpio_write(int pin, int level) {
  if (!valid(pin)) return PICO_ERROR_INVALID_ARG;
  gpio_put((uint)pin, level != 0);
  return PICO_OK;
}

int mspinel_gpio_read(int pin) {
  if (!valid(pin)) return 0;
  if (!(gated[pin / 32] & (1u << (pin % 32)))) return gpio_get((uint)pin);
  uint32_t save = save_and_disable_interrupts();
  gpio_set_input_enabled((uint)pin, true);
  busy_wait_at_least_cycles(8); /* the input's synchronizer */
  int level = gpio_get((uint)pin);
  gpio_set_input_enabled((uint)pin, false);
  restore_interrupts(save);
  return level;
}
