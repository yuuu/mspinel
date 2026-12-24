/* The SDK's SPI controller (hardware/spi.h, the PL022) behind plain-int
   functions, so the Ruby side binds them with ffi_func. The PL022 raises
   its own chip select between bytes in modes 0 and 2 and knows no LSB
   first: the chip select is a GPIO driven here, held for the whole
   transfer, and the bits are turned around in software. */
#include "pico.h"
#include "hardware/gpio.h"
#include "hardware/clocks.h"
#include "hardware/spi.h"
#include "FreeRTOS.h"
#include "semphr.h"
#include "rpspinel_err.h"

static struct {
  SemaphoreHandle_t lock; /* made by the first open, and kept */
  bool opened, configured, lsb_first;
  int cs;                 /* below 0: the program drives one itself */
} units[NUM_SPIS];

static bool valid(int unit) { return unit >= 0 && unit < NUM_SPIS; }
static bool valid_pin(int pin) { return pin >= 0 && pin < NUM_BANK0_GPIOS; }
static spi_inst_t *inst(int unit) { return SPI_INSTANCE(unit); }

int rpspinel_spi_unit_count(void) { return NUM_SPIS; }

/* The unit whose SCK is on sck, or -1. Each eight pins are a unit's, and
   of each four the third is SCK, the fourth TX (COPI), the first RX
   (CIPO). */
int rpspinel_spi_unit_of(int sck) { return valid_pin(sck) && (sck & 3) == 2 ? (sck >> 3) & 1 : -1; }

static bool wired(int unit, int pin, int function) {
  return pin < 0 || (valid_pin(pin) && (pin & 3) == function && ((pin >> 3) & 1) == unit);
}

/* The unit on SCK, COPI and CIPO; a data pin below 0 is not used. */
int rpspinel_spi_open(int unit, int sck, int copi, int cipo) {
  if (!valid(unit) || rpspinel_spi_unit_of(sck) != unit) return PICO_ERROR_INVALID_ARG;
  if (!wired(unit, copi, 3) || !wired(unit, cipo, 0)) return PICO_ERROR_INVALID_ARG;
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
  spi_init(inst(unit), 1000000);
  gpio_set_function((uint)sck, GPIO_FUNC_SPI);
  if (copi >= 0) gpio_set_function((uint)copi, GPIO_FUNC_SPI);
  if (cipo >= 0) gpio_set_function((uint)cipo, GPIO_FUNC_SPI);
  units[unit].opened = true;
  units[unit].configured = false;
  units[unit].cs = -1;
  xSemaphoreGive(units[unit].lock);
  return PICO_OK;
}

/* The device: clock in Hz (the nearest below that the divider makes), SPI
   mode 0 to 3, bit order, and the chip select driven low for each transfer
   (any pin; below 0: none). */
int rpspinel_spi_device(int unit, int frequency, int mode, int lsb_first, int cs) {
  if (!valid(unit) || !units[unit].opened || mode < 0 || mode > 3) return PICO_ERROR_INVALID_ARG;
  /* the divider goes from 2 to 65024 */
  uint32_t peri = clock_get_hz(clk_peri);
  if (frequency <= 0 || (uint32_t)frequency < peri / 65024 + 1) return PICO_ERROR_INVALID_ARG;
  if (cs >= 0 && !valid_pin(cs)) return PICO_ERROR_INVALID_ARG;
  xSemaphoreTake(units[unit].lock, portMAX_DELAY);
  spi_set_baudrate(inst(unit), (uint32_t)frequency > peri / 2 ? peri / 2 : (uint)frequency);
  spi_set_format(inst(unit), 8, (spi_cpol_t)(mode >> 1), (spi_cpha_t)(mode & 1), SPI_MSB_FIRST);
  units[unit].lsb_first = lsb_first != 0;
  if (cs >= 0 && cs != units[unit].cs) {
    gpio_init((uint)cs);
    gpio_put((uint)cs, 1);
    gpio_set_dir((uint)cs, true);
  }
  units[unit].cs = cs;
  units[unit].configured = true;
  xSemaphoreGive(units[unit].lock);
  return PICO_OK;
}

static uint8_t reversed(uint8_t b) {
  uint32_t r;
  __asm("rbit %0, %1" : "=r"(r) : "r"((uint32_t)b));
  return (uint8_t)(r >> 24);
}

/* Clocks out the len bytes of tx while clocking len bytes into rx (NULL:
   the bytes read are dropped). */
int rpspinel_spi_transfer(int unit, const char *tx, void *rx, int len) {
  if (!valid(unit) || !units[unit].configured || len < 0) return PICO_ERROR_INVALID_ARG;
  xSemaphoreTake(units[unit].lock, portMAX_DELAY);
  const uint8_t *out = (const uint8_t *)tx;
  uint8_t *in = rx;
  int cs = units[unit].cs;
  if (cs >= 0) gpio_put((uint)cs, 0);
  if (units[unit].lsb_first) {
    for (int i = 0; i < len; i++) {
      uint8_t b = reversed(out[i]);
      spi_write_read_blocking(inst(unit), &b, &b, 1);
      if (in) in[i] = reversed(b);
    }
  } else if (in) {
    spi_write_read_blocking(inst(unit), out, in, (size_t)len);
  } else {
    spi_write_blocking(inst(unit), out, (size_t)len);
  }
  if (cs >= 0) gpio_put((uint)cs, 1);
  xSemaphoreGive(units[unit].lock);
  return PICO_OK;
}
