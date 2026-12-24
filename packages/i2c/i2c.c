/* The SDK's I2C controller (hardware/i2c.h) behind plain-int functions, so
   the Ruby side binds them with ffi_func. A transfer waits in the calling
   task; two programs on one unit take turns. */
#include "pico.h"
#include "hardware/gpio.h"
#include "hardware/i2c.h"
#include "FreeRTOS.h"
#include "semphr.h"
#include "rpspinel_err.h"

static struct {
  SemaphoreHandle_t lock; /* made by the first open, and kept */
  uint32_t speed;         /* 0 until opened */
} units[NUM_I2CS];

static bool valid(int unit) { return unit >= 0 && unit < NUM_I2CS; }
static i2c_inst_t *inst(int unit) { return i2c_get_instance((uint)unit); }

int rpspinel_i2c_port_count(void) { return NUM_I2CS; }

/* The unit whose SCL is on scl and SDA on sda, as the chip wires them (SDA
   on the even pins, SCL on the odd, the units taking turns by the pair),
   or -1. */
int rpspinel_i2c_unit_of(int scl, int sda) {
  if (scl < 0 || scl >= NUM_BANK0_GPIOS || sda < 0 || sda >= NUM_BANK0_GPIOS) return -1;
  if (!(scl & 1) || (sda & 1) || ((scl >> 1) & 1) != ((sda >> 1) & 1)) return -1;
  return (scl >> 1) & 1;
}

/* The unit on SCL and SDA at frequency Hz, with the internal pull-ups on
   (weak: a bus faster than 100 kHz wants external ones) */
int rpspinel_i2c_open(int unit, int scl, int sda, int frequency) {
  if (!valid(unit) || frequency <= 0 || frequency > 1000000) return PICO_ERROR_INVALID_ARG;
  if (rpspinel_i2c_unit_of(scl, sda) != unit) return PICO_ERROR_INVALID_ARG;
  if (!units[unit].lock) {
    SemaphoreHandle_t lock = xSemaphoreCreateMutex();
    if (!lock) return PICO_ERROR_INSUFFICIENT_RESOURCES;
    taskENTER_CRITICAL();
    bool first = !units[unit].lock;
    if (first) units[unit].lock = lock;
    taskEXIT_CRITICAL();
    if (!first) vSemaphoreDelete(lock);
  }
  xSemaphoreTake(units[unit].lock, portMAX_DELAY);
  units[unit].speed = (uint32_t)frequency;
  i2c_init(inst(unit), (uint)frequency);
  gpio_set_function((uint)scl, GPIO_FUNC_I2C);
  gpio_set_function((uint)sda, GPIO_FUNC_I2C);
  gpio_pull_up((uint)scl);
  gpio_pull_up((uint)sda);
  xSemaphoreGive(units[unit].lock);
  return PICO_OK;
}

static int begin(int unit, int addr) {
  if (!valid(unit) || addr < 0 || addr > 0x7f) return PICO_ERROR_INVALID_ARG;
  if (!units[unit].speed) return PICO_ERROR_INVALID_STATE;
  xSemaphoreTake(units[unit].lock, portMAX_DELAY);
  return PICO_OK;
}

/* rc: the bytes a transfer moved, or its error. One that ran out of time
   leaves the controller in the middle of it, so it is set up again. */
static int end(int unit, int rc) {
  if (rc == PICO_ERROR_TIMEOUT) i2c_init(inst(unit), units[unit].speed);
  xSemaphoreGive(units[unit].lock);
  return rc < 0 ? rc : PICO_OK;
}

/* S, addr W, the len bytes of data, P */
int rpspinel_i2c_write(int unit, int addr, const char *data, int len, int timeout_ms) {
  int rc = begin(unit, addr);
  if (rc != PICO_OK) return rc;
  return end(unit,
             i2c_write_timeout_us(inst(unit), (uint8_t)addr, (const uint8_t *)data, (size_t)len, false,
                                  (uint)timeout_ms * 1000));
}

/* With out_len 0: S, addr R, len bytes into buf, P. Otherwise the out_len
   bytes of out are written first and a repeated start comes before the
   read: S, addr W, out, Sr, addr R, len bytes, P. */
int rpspinel_i2c_read(int unit, int addr, const char *out, int out_len, void *buf, int len, int timeout_ms) {
  int rc = begin(unit, addr);
  if (rc != PICO_OK) return rc;
  uint us = (uint)timeout_ms * 1000;
  if (out_len > 0)
    rc = i2c_write_timeout_us(inst(unit), (uint8_t)addr, (const uint8_t *)out, (size_t)out_len, true, us);
  if (rc >= 0) rc = i2c_read_timeout_us(inst(unit), (uint8_t)addr, buf, (size_t)len, false, us);
  return end(unit, rc);
}

/* PICO_OK when a device answers addr with an ACK, the code of
   rpspinel_i2c_not_found when none does. The controller cannot send an
   address alone, so a byte is read. */
int rpspinel_i2c_probe(int unit, int addr, int timeout_ms) {
  char byte;
  return rpspinel_i2c_read(unit, addr, NULL, 0, &byte, 1, timeout_ms);
}

/* what the SDK answers when the device does not acknowledge */
int rpspinel_i2c_not_found(void) { return PICO_ERROR_GENERIC; }
