/* A quadrature encoder counted by a PIO state machine, behind plain-int
   functions so the Ruby side binds them with ffi_func. The state machine
   samples both phases, looks the change up in a jump table and keeps the
   count (32 bits, x4: every edge of both) in its Y register, with no
   interrupt and no CPU time; it pushes the count after each sample, and a
   read takes the newest.

   The program is the one of pico-examples' quadrature_encoder
   (Copyright (c) 2023 Raspberry Pi (Trading) Ltd., BSD-3-Clause; see
   THIRD_PARTY.md), written out here so that the build needs no pioasm. It
   is 24 instructions long and must sit at address 0, so a PIO block holds
   it once, for its four state machines. */
#include "pico.h"
#include "hardware/clocks.h"
#include "hardware/gpio.h"
#include "hardware/pio.h"
#include "hardware/timer.h"
#include "FreeRTOS.h"
#include "semphr.h"
#include "task.h"
#include "rpspinel_err.h"

#define SLOTS (NUM_PIOS * NUM_PIO_STATE_MACHINES)
/* the longest way round the program, from one sample to the next */
#define LOOP_CYCLES 10

enum { DECREMENT = 14, UPDATE = 15, INCREMENT = 21, WRAP = 23 };

typedef struct {
  bool used, counting;
  PIO pio;
  uint sm;
  bool reversed; /* phase A is the higher pin */
  int32_t zero;  /* the count at the last clear */
} counter;

/* The state machines are the firmware's, as the pins are, so the table is
   shared by every program rather than kept per VM. */
static counter slots[SLOTS];
static bool loaded[NUM_PIOS];
static SemaphoreHandle_t lock;

static bool take_lock(void) {
  if (!lock) {
    SemaphoreHandle_t made = xSemaphoreCreateMutex();
    if (!made) return false;
    taskENTER_CRITICAL();
    bool first = !lock;
    if (first) lock = made;
    taskEXIT_CRITICAL();
    if (!first) vSemaphoreDelete(made);
  }
  xSemaphoreTake(lock, portMAX_DELAY);
  return true;
}
static void give_lock(void) { xSemaphoreGive(lock); }

static bool valid(int s) { return s >= 0 && s < SLOTS && slots[s].used; }

/* A free slot, or -1 when all are taken. */
int rpspinel_pulse_counter_new(void) {
  int found = -1;
  if (!take_lock()) return -1;
  for (int s = 0; s < SLOTS && found < 0; s++) {
    if (!slots[s].used) {
      slots[s] = (counter){ .used = true };
      found = s;
    }
  }
  give_lock();
  return found;
}

/* Gives slot s back, its state machine stopped. */
void rpspinel_pulse_counter_close(int s) {
  if (!valid(s) || !take_lock()) return;
  if (slots[s].counting) {
    pio_sm_set_enabled(slots[s].pio, slots[s].sm, false);
    pio_sm_unclaim(slots[s].pio, slots[s].sm);
  }
  slots[s] = (counter){ 0 };
  give_lock();
}

/* The program: 16 jumps, indexed by the last sample and this one (two bits
   each, the lower pin's the lower), of which the last two are the start of
   the rest. The lower pin leading counts down. */
static bool load(PIO pio) {
  uint16_t code[] = {
    /* 00 */ pio_encode_jmp(UPDATE),
    pio_encode_jmp(DECREMENT),
    pio_encode_jmp(INCREMENT),
    pio_encode_jmp(UPDATE),
    /* 01 */ pio_encode_jmp(INCREMENT),
    pio_encode_jmp(UPDATE),
    pio_encode_jmp(UPDATE),
    pio_encode_jmp(DECREMENT),
    /* 10 */ pio_encode_jmp(DECREMENT),
    pio_encode_jmp(UPDATE),
    pio_encode_jmp(UPDATE),
    pio_encode_jmp(INCREMENT),
    /* 11 */ pio_encode_jmp(UPDATE),
    pio_encode_jmp(INCREMENT),
    /* DECREMENT, and 11 to 10 */ pio_encode_jmp_y_dec(UPDATE),
    /* UPDATE, and 11 to 11 */ pio_encode_mov(pio_isr, pio_y),
    pio_encode_push(false, false),
    /* the last two bits, then the pins; jump to the four */
    pio_encode_out(pio_isr, 2),
    pio_encode_in(pio_pins, 2),
    pio_encode_mov(pio_osr, pio_isr),
    pio_encode_mov(pio_pc, pio_isr),
    /* INCREMENT: a decrement of the complement */
    pio_encode_mov_not(pio_y, pio_y),
    pio_encode_jmp_y_dec(INCREMENT + 2),
    pio_encode_mov_not(pio_y, pio_y),
  };
  const pio_program_t program = { .instructions = code, .length = count_of(code), .origin = 0 };
  return pio_can_add_program(pio, &program) && pio_add_program(pio, &program) >= 0;
}

/* A state machine of a PIO that has the program, or takes it now, and sees
   both pins */
static int claim(counter *c, uint high) {
  uint base = high >= 32 ? 16 : 0;
  for (uint i = 0; i < NUM_PIOS; i++) {
    PIO pio = PIO_INSTANCE(i);
    if (loaded[i]) {
      if (pio_get_gpio_base(pio) != base) continue;
    } else {
      if (pio_get_gpio_base(pio) != base && pio_set_gpio_base(pio, base) != PICO_OK) continue;
      if (!load(pio)) continue;
      loaded[i] = true;
    }
    int sm = pio_claim_unused_sm(pio, false);
    if (sm >= 0) {
      c->pio = pio;
      c->sm = (uint)sm;
      return PICO_OK;
    }
  }
  return PICO_ERROR_INSUFFICIENT_RESOURCES;
}

/* Starts slot s counting the A/B phases on pin_a and pin_b, two pins side
   by side; the pins are sampled every glitch_ns, or with 0 as fast as the
   state machine goes. */
int rpspinel_pulse_counter_setup(int s, int pin_a, int pin_b, int glitch_ns, int pull_up) {
  if (!valid(s) || slots[s].counting || glitch_ns < 0) return PICO_ERROR_INVALID_ARG;
  if (pin_a < 0 || pin_a >= NUM_BANK0_GPIOS || pin_b < 0 || pin_b >= NUM_BANK0_GPIOS) return PICO_ERROR_INVALID_ARG;
  if (pin_a - pin_b != 1 && pin_b - pin_a != 1) return PICO_ERROR_INVALID_ARG;
  /* in 256ths, 1 to 65535 */
  uint64_t div = (uint64_t)glitch_ns * clock_get_hz(clk_sys) / 1000000000u * 256 / LOOP_CYCLES;
  if (div < 256) div = 256;
  if (div >= (uint64_t)65536 * 256) return PICO_ERROR_INVALID_ARG;
  uint low = (uint)(pin_a < pin_b ? pin_a : pin_b);
  counter *c = &slots[s];

  if (!take_lock()) return PICO_ERROR_INSUFFICIENT_RESOURCES;
  int err = claim(c, low + 1);
  give_lock();
  if (err != PICO_OK) return err;

  for (uint pin = low; pin <= low + 1; pin++) {
    gpio_init(pin);
    /* open-collector encoder outputs need the pull-ups */
    gpio_set_pulls(pin, pull_up != 0, false);
  }
  if (pull_up) busy_wait_us(10); /* the lines rise */
  pio_sm_config cfg = pio_get_default_sm_config();
  sm_config_set_wrap(&cfg, UPDATE, WRAP);
  sm_config_set_in_pins(&cfg, low);
  sm_config_set_in_shift(&cfg, false, false, 32);
  sm_config_set_out_shift(&cfg, true, false, 32);
  sm_config_set_fifo_join(&cfg, PIO_FIFO_JOIN_NONE);
  sm_config_set_clkdiv_int_frac8(&cfg, (uint32_t)(div >> 8), (uint8_t)div);
  pio_sm_init(c->pio, c->sm, UPDATE, &cfg);
  pio_sm_exec(c->pio, c->sm, pio_encode_set(pio_y, 0));
  /* the pins as they are now are the last sample: no edge at the start */
  pio_sm_exec(c->pio, c->sm, pio_encode_mov(pio_osr, pio_pins));
  c->reversed = pin_a > pin_b;
  c->zero = 0;
  c->counting = true;
  pio_sm_set_enabled(c->pio, c->sm, true);
  return PICO_OK;
}

/* The state machine's own count: the newest it pushed. The FIFO may hold
   older ones, as many as its level says; the next after them is new. */
static int32_t position(counter *c) {
  uint old = pio_sm_get_rx_fifo_level(c->pio, c->sm);
  int32_t n;
  do { n = (int32_t)pio_sm_get_blocking(c->pio, c->sm); } while (old-- > 0);
  return c->reversed ? -n : n;
}

/* The count of slot s since its start or its last clear, 0 for one not
   counting */
int rpspinel_pulse_counter_count(int s) {
  if (!valid(s) || !slots[s].counting || !take_lock()) return 0;
  int32_t n = (int32_t)((uint32_t)position(&slots[s]) - (uint32_t)slots[s].zero);
  give_lock();
  return n;
}

int rpspinel_pulse_counter_clear(int s) {
  if (!valid(s) || !slots[s].counting) return PICO_ERROR_INVALID_STATE;
  if (!take_lock()) return PICO_ERROR_INSUFFICIENT_RESOURCES;
  slots[s].zero = position(&slots[s]);
  give_lock();
  return PICO_OK;
}

int rpspinel_pulse_counter_none_left(void) { return PICO_ERROR_INSUFFICIENT_RESOURCES; }
