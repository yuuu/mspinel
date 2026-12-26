/* mspinel_pulse_counter.h for the host tests: four counters, whose counts
   are what stub_pulse_counter_turn sets. It records the last open's
   arguments, and stub_pulse_counter_fail_open makes the next one fail. */
#include "mspinel_err.h"
#include "mspinel_pulse_counter.h"
#include "stub.h"

#define COUNTERS 4

static int opened, counts[COUNTERS], open_args[4], fail_open;

int mspinel_pulse_counter_open(int pin_a, int pin_b, int glitch_ns, int pull_up) {
  open_args[0] = pin_a;
  open_args[1] = pin_b;
  open_args[2] = glitch_ns;
  open_args[3] = pull_up;
  if (fail_open) {
    fail_open = 0;
    return mspinel_fail(-1, "the pins must be side by side");
  }
  return opened < COUNTERS ? opened++ : mspinel_fail(-1, "every counter is taken");
}

int mspinel_pulse_counter_count(int c) { return c >= 0 && c < opened ? counts[c] : 0; }

int mspinel_pulse_counter_clear(int c) {
  if (c < 0 || c >= opened) return PICO_ERROR_INVALID_STATE;
  counts[c] = 0;
  return PICO_OK;
}

/* test-only */
void stub_pulse_counter_turn(int c, int delta) { counts[c] += delta; }
void stub_pulse_counter_fail_open(void) { fail_open = 1; }
int stub_pulse_counter_open_arg(int i) { return open_args[i]; }
