/* mspinel_uart.h for the host tests: two units, on which nothing comes in
   but what stub_uart_receive queues. A read that would wait for more than
   that answers -1. It records the arguments of the last config and set_pin
   call, the last break, and the bytes written since the last config. */
#include <string.h>
#include "mspinel_uart.h"
#include "stub.h"

static int config_args[6], pin_args[5];
static int fail_config, fail_write;
static int break_us, sent_len, held;
static unsigned char sent[STUB_BYTES];
static char queue[STUB_BYTES];

static int take(int *fail) {
  int err = *fail;
  *fail = PICO_OK;
  return err;
}

int mspinel_uart_port_count(void) { return 2; }

int mspinel_uart_open(int unit) {
  (void)unit;
  return PICO_OK;
}

int mspinel_uart_config(int unit, int baudrate, int data_bits, int stop_bits, int parity, int flow_control) {
  int a[6] = { unit, baudrate, data_bits, stop_bits, parity, flow_control };
  memcpy(config_args, a, sizeof a);
  sent_len = 0;
  return take(&fail_config);
}

int mspinel_uart_set_pin(int unit, int txd, int rxd, int rts, int cts) {
  int a[5] = { unit, txd, rxd, rts, cts };
  memcpy(pin_args, a, sizeof a);
  return PICO_OK;
}

int mspinel_uart_write(int unit, const char *data, int len) {
  (void)unit;
  if (take(&fail_write) != PICO_OK) return -1;
  for (int i = 0; i < len && sent_len < STUB_BYTES; i++) sent[sent_len++] = (unsigned char)data[i];
  return len;
}

int mspinel_uart_read(int unit, void *buf, int len) {
  (void)unit;
  if (len > held) return -1;
  memcpy(buf, queue, (size_t)len);
  held -= len;
  memmove(queue, queue + len, (size_t)held);
  return len;
}

int mspinel_uart_available(int unit) {
  (void)unit;
  return held;
}

int mspinel_uart_flush(int unit) {
  (void)unit;
  return PICO_OK;
}

int mspinel_uart_clear_rx(int unit) {
  (void)unit;
  held = 0;
  return PICO_OK;
}

int mspinel_uart_send_break(int unit, int us) {
  (void)unit;
  break_us = us;
  return PICO_OK;
}

/* test-only */
void stub_uart_receive(const char *data, int len) {
  if (len > STUB_BYTES - held) len = STUB_BYTES - held;
  memcpy(queue + held, data, (size_t)len);
  held += len;
}
void stub_uart_fail_config(int err) { fail_config = err; }
void stub_uart_fail_write(int err) { fail_write = err; }
int stub_uart_config_arg(int i) { return config_args[i]; }
int stub_uart_pin_arg(int i) { return pin_args[i]; }
int stub_uart_break_us(void) { return break_us; }
int stub_uart_sent_len(void) { return sent_len; }
int stub_uart_sent_byte(int i) { return sent[i]; }
