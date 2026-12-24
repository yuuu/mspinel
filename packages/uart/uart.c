/* The SDK's UART (hardware/uart.h) behind plain-int functions, so the Ruby
   side binds them with ffi_func. What comes in is taken off the 32-byte
   FIFO by an interrupt into a buffer of 1 KB a unit, on which a read
   sleeps. Parity and flow control arrive as the package's own codes
   (UART::NONE and the rest in uart.rb). */
#include <time.h>
#include "pico.h"
#include "hardware/gpio.h"
#include "hardware/irq.h"
#include "hardware/uart.h"
#include "FreeRTOS.h"
#include "stream_buffer.h"
#include "task.h"
#include "rpspinel_err.h"

/* the codes of uart.rb's UART::NONE, EVEN, ODD and RTSCTS */
enum { NONE = 0, EVEN = 1, ODD = 2, RTSCTS = 3 };

#define RX_BUFFER 1024

static StreamBufferHandle_t received[NUM_UARTS];

static bool valid(int unit) { return unit >= 0 && unit < NUM_UARTS; }
static bool opened(int unit) { return valid(unit) && received[unit]; }
static uart_inst_t *inst(int unit) { return uart_get_instance((uint)unit); }

int rpspinel_uart_port_count(void) { return NUM_UARTS; }

static void on_receive(int unit) {
  BaseType_t woken = pdFALSE;
  while (uart_is_readable(inst(unit))) {
    char c = uart_getc(inst(unit));
    xStreamBufferSendFromISR(received[unit], &c, 1, &woken); /* full: dropped */
  }
  portYIELD_FROM_ISR(woken);
}
static void on_receive0(void) { on_receive(0); }
static void on_receive1(void) { on_receive(1); }

/* Sets the unit up unless it is already, with its receive buffer. The
   console's (unit 0) goes on printing; what comes in goes to the buffer
   from now on, and no longer to $stdin. */
int rpspinel_uart_open(int unit) {
  if (!valid(unit)) return PICO_ERROR_INVALID_ARG;
  if (received[unit]) return PICO_OK;
  StreamBufferHandle_t b = xStreamBufferCreate(RX_BUFFER, 1);
  if (!b) return PICO_ERROR_INSUFFICIENT_RESOURCES;
  if (!uart_is_enabled(inst(unit))) uart_init(inst(unit), 9600);
  received[unit] = b;
  irq_set_exclusive_handler(UART_IRQ_NUM(inst(unit)), unit == 0 ? on_receive0 : on_receive1);
  irq_set_enabled(UART_IRQ_NUM(inst(unit)), true);
  uart_set_irqs_enabled(inst(unit), true, false);
  return PICO_OK;
}

int rpspinel_uart_config(int unit, int baudrate, int data_bits, int stop_bits, int parity, int flow_control) {
  if (!opened(unit) || baudrate <= 0) return PICO_ERROR_INVALID_ARG;
  if (data_bits < 5 || data_bits > 8 || stop_bits < 1 || stop_bits > 2) return PICO_ERROR_INVALID_ARG;
  if (parity != NONE && parity != EVEN && parity != ODD) return PICO_ERROR_INVALID_ARG;
  if (flow_control != NONE && flow_control != RTSCTS) return PICO_ERROR_INVALID_ARG;
  uart_tx_wait_blocking(inst(unit));
  uart_set_baudrate(inst(unit), (uint)baudrate);
  uart_set_format(inst(unit), (uint)data_bits, (uint)stop_bits,
                  parity == EVEN      ? UART_PARITY_EVEN
                      : parity == ODD ? UART_PARITY_ODD
                                      : UART_PARITY_NONE);
  uart_set_hw_flow(inst(unit), flow_control == RTSCTS, flow_control == RTSCTS);
  return PICO_OK;
}

/* Which signal each pin of four carries (TX, RX, CTS, RTS), or with the
   second function (TX, RX on the last two); the fours go to units 0, 1, 1,
   0 and so on. */
static bool wired(int unit, int pin, int a, int b) {
  if (pin < 0) return true;
  if (pin >= NUM_BANK0_GPIOS || (((pin + 4) >> 3) & 1) != unit) return false;
  return (pin & 3) == a || (pin & 3) == b;
}

/* A pin below 0 is left as it is. */
int rpspinel_uart_set_pin(int unit, int txd, int rxd, int rts, int cts) {
  if (!opened(unit)) return PICO_ERROR_INVALID_ARG;
  if (!wired(unit, txd, 0, 2) || !wired(unit, rxd, 1, 3) || !wired(unit, cts, 2, 2) || !wired(unit, rts, 3, 3))
    return PICO_ERROR_INVALID_ARG;
  if (txd >= 0) gpio_set_function((uint)txd, UART_FUNCSEL_NUM(inst(unit), (uint)txd));
  if (rxd >= 0) {
    gpio_set_function((uint)rxd, UART_FUNCSEL_NUM(inst(unit), (uint)rxd));
    gpio_pull_up((uint)rxd); /* idle, not noise, with nothing connected */
  }
  if (cts >= 0) gpio_set_function((uint)cts, GPIO_FUNC_UART);
  if (rts >= 0) gpio_set_function((uint)rts, GPIO_FUNC_UART);
  return PICO_OK;
}

/* Waits until all len bytes are in the hardware FIFO and returns len, or
   -1. Another task runs while the FIFO is full. */
int rpspinel_uart_write(int unit, const char *data, int len) {
  if (!opened(unit)) return -1;
  for (int i = 0; i < len; i++) {
    while (!uart_is_writable(inst(unit))) vTaskDelay(1);
    uart_putc_raw(inst(unit), data[i]);
  }
  return len;
}

/* Waits until len bytes have come and returns len, or -1. */
int rpspinel_uart_read(int unit, void *buf, int len) {
  if (!opened(unit)) return -1;
  for (int got = 0; got < len;)
    got += (int)xStreamBufferReceive(received[unit], (char *)buf + got, (size_t)(len - got), portMAX_DELAY);
  return len;
}

/* the bytes the receive buffer holds, or -1 */
int rpspinel_uart_available(int unit) { return opened(unit) ? (int)xStreamBufferBytesAvailable(received[unit]) : -1; }

/* Waits until everything queued has gone out on the line. */
int rpspinel_uart_flush(int unit) {
  if (!opened(unit)) return PICO_ERROR_INVALID_ARG;
  uart_tx_wait_blocking(inst(unit));
  return PICO_OK;
}

int rpspinel_uart_clear_rx(int unit) {
  if (!opened(unit)) return PICO_ERROR_INVALID_ARG;
  char dropped[32];
  while (xStreamBufferReceive(received[unit], dropped, sizeof dropped, 0) > 0) {}
  return PICO_OK;
}

/* A break: once everything queued has gone out, TXD is held low for the
   given microseconds. */
int rpspinel_uart_send_break(int unit, int us) {
  if (!opened(unit) || us <= 0) return PICO_ERROR_INVALID_ARG;
  uart_tx_wait_blocking(inst(unit));
  uart_set_break(inst(unit), true);
  struct timespec ts = { .tv_sec = us / 1000000, .tv_nsec = (long)(us % 1000000) * 1000 };
  nanosleep(&ts, NULL);
  uart_set_break(inst(unit), false);
  return PICO_OK;
}
