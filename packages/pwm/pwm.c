/* The RP2350's PWM behind plain-int and double functions, so the Ruby side
   binds them with ffi_func. The chip has a slice (a counter, and so a
   frequency) for every two pins, its channels A and B: a pin's slice and
   channel are fixed, and the pins 16 apart below GPIO32 share theirs. The
   duty resolution is the finest the frequency allows, 16 bits at most. */
#include <math.h>
#include "pico.h"
#include "hardware/clocks.h"
#include "hardware/gpio.h"
#include "hardware/pwm.h"
#include "FreeRTOS.h"
#include "task.h"
#include "rpspinel_err.h"

/* a channel is numbered slice * 2 + (0 for A, 1 for B) */
#define CHANNELS (NUM_PWM_SLICES * 2)

static struct {
  bool used, running;
  int pin;
} channels[CHANNELS];

static struct {
  uint32_t freq; /* Hz, 0 while neither channel runs */
  uint32_t top;  /* counts in a cycle */
} slices[NUM_PWM_SLICES];

static bool valid(int c) { return c >= 0 && c < CHANNELS && channels[c].used; }

/* The channel of pin, not started yet; -1 when another pin has it, -2 for
   no such pin. The same pin may be opened again. */
int rpspinel_pwm_open(int pin) {
  if (pin < 0 || pin >= NUM_BANK0_GPIOS) return -2;
  int c = (int)(pwm_gpio_to_slice_num((uint)pin) * 2 + pwm_gpio_to_channel((uint)pin));
  taskENTER_CRITICAL();
  bool taken = channels[c].used && channels[c].pin != pin;
  if (!taken) {
    channels[c].used = true;
    channels[c].pin = pin;
  }
  taskEXIT_CRITICAL();
  return taken ? -1 : c;
}

/* the pin that has the channel pin would (for the message) */
int rpspinel_pwm_holder(int pin) {
  return channels[pwm_gpio_to_slice_num((uint)pin) * 2 + pwm_gpio_to_channel((uint)pin)].pin;
}

/* Stops channel c: the pin becomes a plain output, low. */
static void stop(int c) {
  if (!channels[c].running) return;
  uint pin = (uint)channels[c].pin;
  gpio_init(pin);
  gpio_put(pin, 0);
  gpio_set_dir(pin, true);
  channels[c].running = false;
  if (!channels[c ^ 1].running) {
    pwm_set_enabled((uint)c / 2, false);
    slices[c / 2].freq = 0;
  }
}

/* Stops channel c and gives it back. */
void rpspinel_pwm_close(int c) {
  if (!valid(c)) return;
  stop(c);
  channels[c].used = false;
}

/* Starts channel c at freq Hz with duty a fraction from 0 to 1, or changes
   them while it runs. freq 0 stops it, low. The slice's other channel, if
   running, holds the frequency: another one answers
   PICO_ERROR_RESOURCE_IN_USE, and c stops. */
int rpspinel_pwm_set(int c, int freq, double duty) {
  if (!valid(c) || freq < 0) return PICO_ERROR_INVALID_ARG;
  uint slice = (uint)c / 2;
  if (freq == 0) {
    stop(c);
    return PICO_OK;
  }
  if (slices[slice].freq != (uint32_t)freq) {
    if (channels[c ^ 1].running) {
      stop(c);
      return PICO_ERROR_RESOURCE_IN_USE;
    }
    /* the clock divider, in sixteenths, that brings a cycle to 65535
       counts or fewer; its most is 255 15/16 */
    uint64_t clock16 = (uint64_t)clock_get_hz(clk_sys) * 16;
    uint64_t div = (clock16 + (uint64_t)freq * 65535 - 1) / ((uint64_t)freq * 65535);
    if (div < 16) div = 16;
    uint64_t top = (clock16 + div * (uint64_t)freq / 2) / (div * (uint64_t)freq);
    if (div > 0xfff || top < 2) {
      stop(c);
      return PICO_ERROR_INVALID_ARG;
    }
    pwm_set_clkdiv_int_frac4(slice, (uint32_t)(div / 16), (uint8_t)(div % 16));
    pwm_set_wrap(slice, (uint16_t)(top - 1));
    slices[slice].freq = (uint32_t)freq;
    slices[slice].top = (uint32_t)top;
  }
  if (duty < 0) duty = 0;
  if (duty > 1) duty = 1;
  /* a level of top or over is high for the whole cycle */
  pwm_set_chan_level(slice, (uint)c & 1, (uint16_t)lround(duty * (double)slices[slice].top));
  if (!channels[c].running) {
    gpio_set_function((uint)channels[c].pin, GPIO_FUNC_PWM);
    channels[c].running = true;
  }
  pwm_set_enabled(slice, true);
  return PICO_OK;
}

int rpspinel_pwm_running(int c) { return valid(c) && channels[c].running; }

/* the frequency channel c's slice runs at, 0 while stopped */
int rpspinel_pwm_slice_frequency(int c) { return valid(c) ? (int)slices[c / 2].freq : 0; }

int rpspinel_pwm_in_use(void) { return PICO_ERROR_RESOURCE_IN_USE; }
