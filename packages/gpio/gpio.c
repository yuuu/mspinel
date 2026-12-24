/* The SDK's GPIO behind plain-int functions, so the Ruby side binds them
   with ffi_func. */
#include "pico.h"
#include "hardware/gpio.h"
#include "hardware/sync.h"
#include "FreeRTOS.h"
#include "task.h"
#include "rpspinel_err.h"

enum { MODE_INPUT = 1, MODE_OUTPUT = 2 }; /* both bits: both */
enum { PULL_NONE, PULL_UP, PULL_DOWN };

int rpspinel_gpio_mode_input(void) { return MODE_INPUT; }
int rpspinel_gpio_mode_output(void) { return MODE_OUTPUT; }
int rpspinel_gpio_mode_input_output(void) { return MODE_INPUT | MODE_OUTPUT; }

int rpspinel_gpio_pull_none(void) { return PULL_NONE; }
int rpspinel_gpio_pull_up(void) { return PULL_UP; }
int rpspinel_gpio_pull_down(void) { return PULL_DOWN; }

/* RP2350-E9: while a pad's input buffer is on, the pad leaks enough
   current above the low threshold to hold itself at about 2.2 V against
   its own pull-down, so a button released would still read high. The
   erratum's way around it: the buffer of a pin pulled down is off but for
   the moment of a read. One bit a pin. */
static volatile uint32_t gated[(NUM_BANK0_GPIOS + 31) / 32];

static bool valid(int pin) { return pin >= 0 && pin < NUM_BANK0_GPIOS; }

static void set_gated(int pin, bool on) {
  taskENTER_CRITICAL();
  if (on) gated[pin / 32] |= 1u << (pin % 32);
  else gated[pin / 32] &= ~(1u << (pin % 32));
  taskEXIT_CRITICAL();
}

int rpspinel_gpio_setup(int pin, int mode, int pull) {
  if (!valid(pin) || mode < MODE_INPUT || mode > (MODE_INPUT | MODE_OUTPUT) || pull < PULL_NONE || pull > PULL_DOWN)
    return PICO_ERROR_INVALID_ARG;
  gpio_init((uint)pin);
  gpio_set_pulls((uint)pin, pull == PULL_UP, pull == PULL_DOWN);
  bool gate = mode == MODE_INPUT && pull == PULL_DOWN;
  set_gated(pin, gate);
  gpio_set_input_enabled((uint)pin, !gate);
  gpio_set_dir((uint)pin, (mode & MODE_OUTPUT) != 0);
  return PICO_OK;
}

int rpspinel_gpio_write(int pin, int level) {
  if (!valid(pin)) return PICO_ERROR_INVALID_ARG;
  gpio_put((uint)pin, level != 0);
  return PICO_OK;
}

int rpspinel_gpio_read(int pin) {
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
