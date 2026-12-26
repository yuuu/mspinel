/* mspinel_pwm.h on the Pico SDK. The chip has a slice (a counter, and so a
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
#include "mspinel_err.h"
#include "mspinel_pwm.h"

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

/* the same pin may be opened again */
int mspinel_pwm_open(int pin) {
  if (pin < 0 || pin >= NUM_BANK0_GPIOS) return mspinel_fail(-1, "cannot output PWM");
  int c = (int)(pwm_gpio_to_slice_num((uint)pin) * 2 + pwm_gpio_to_channel((uint)pin));
  taskENTER_CRITICAL();
  int holder = channels[c].pin;
  bool taken = channels[c].used && holder != pin;
  if (!taken) {
    channels[c].used = true;
    channels[c].pin = pin;
  }
  taskEXIT_CRITICAL();
  return taken ? mspinel_fail(-1, "shares its channel with GPIO%d, a PWM already", holder) : c;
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

void mspinel_pwm_close(int c) {
  if (!valid(c)) return;
  stop(c);
  channels[c].used = false;
}

/* The slice's other channel, if running, holds the frequency. */
int mspinel_pwm_set(int c, int freq, double duty) {
  if (!valid(c) || freq < 0) return mspinel_fail(PICO_ERROR_INVALID_ARG, "no such output");
  uint slice = (uint)c / 2;
  if (freq == 0) {
    stop(c);
    return PICO_OK;
  }
  if (slices[slice].freq != (uint32_t)freq) {
    if (channels[c ^ 1].running) {
      stop(c);
      return mspinel_fail(PICO_ERROR_RESOURCE_IN_USE, "GPIO%d's pair runs at %u Hz", channels[c].pin ^ 1,
                          (unsigned)slices[slice].freq);
    }
    /* the clock divider, in sixteenths, that brings a cycle to 65535
       counts or fewer; its most is 255 15/16 */
    uint64_t clock16 = (uint64_t)clock_get_hz(clk_sys) * 16;
    uint64_t div = (clock16 + (uint64_t)freq * 65535 - 1) / ((uint64_t)freq * 65535);
    if (div < 16) div = 16;
    uint64_t top = (clock16 + div * (uint64_t)freq / 2) / (div * (uint64_t)freq);
    if (div > 0xfff || top < 2) {
      stop(c);
      return mspinel_fail(PICO_ERROR_INVALID_ARG, div > 0xfff ? "too slow for the chip" : "too fast for the chip");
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

int mspinel_pwm_running(int c) { return valid(c) && channels[c].running; }
