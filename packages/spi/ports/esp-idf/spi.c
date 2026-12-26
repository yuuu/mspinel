/* mspinel_spi.h on ESP-IDF (driver/spi_master.h). The units are SPI2 and
   SPI3 (SPI1 holds the flash); each has one bus and one device on it, added
   again whenever the mode changes. The driver lets one task at a time use a
   device, hence the lock. */
#include <stdbool.h>
#include <stddef.h>
#include "driver/spi_master.h"
#include "freertos/FreeRTOS.h"
#include "freertos/semphr.h"
#include "mspinel_spi.h"

#define MSPINEL_SPI_FIRST_UNIT 2
#define MSPINEL_SPI_LAST_UNIT  SOC_SPI_PERIPH_NUM
#define MSPINEL_SPI_UNITS      (MSPINEL_SPI_LAST_UNIT - MSPINEL_SPI_FIRST_UNIT + 1)
/* the most one transaction carries; a longer transfer is split, with the
   chip select held between the pieces */
#define MSPINEL_SPI_CHUNK 4092

static SemaphoreHandle_t locks[MSPINEL_SPI_UNITS]; /* made by the first open, and kept */
static portMUX_TYPE making_lock = portMUX_INITIALIZER_UNLOCKED;
static bool opened[MSPINEL_SPI_UNITS];
static spi_device_handle_t devices[MSPINEL_SPI_UNITS];

static int valid_unit(int unit) { return unit >= MSPINEL_SPI_FIRST_UNIT && unit <= MSPINEL_SPI_LAST_UNIT; }
/* SPI2 is SPI2_HOST and so on */
static spi_host_device_t host(int unit) { return (spi_host_device_t)(SPI2_HOST + unit - 2); }
static int slot(int unit) { return unit - MSPINEL_SPI_FIRST_UNIT; }

/* any pins go to any unit; the setup refuses the ones that cannot */
int mspinel_spi_unit_for(int unit, int sck) {
  (void)sck;
  if (unit == MSPINEL_SPI_ANY_UNIT) return MSPINEL_SPI_FIRST_UNIT;
  return valid_unit(unit) ? unit : MSPINEL_SPI_NO_UNIT;
}

static bool lock(int unit) {
  return valid_unit(unit) && locks[slot(unit)] && xSemaphoreTake(locks[slot(unit)], portMAX_DELAY);
}
static int unlock(int unit, esp_err_t err) {
  xSemaphoreGive(locks[slot(unit)]);
  return err;
}

static bool make_lock(int i) {
  if (locks[i]) return true;
  SemaphoreHandle_t made = xSemaphoreCreateMutex();
  if (!made) return false;
  taskENTER_CRITICAL(&making_lock);
  bool first = !locks[i];
  if (first) locks[i] = made;
  taskEXIT_CRITICAL(&making_lock);
  if (!first) vSemaphoreDelete(made);
  return true;
}

static void close_unit(int unit) {
  int i = slot(unit);
  if (devices[i]) {
    spi_bus_remove_device(devices[i]);
    devices[i] = NULL;
  }
  if (opened[i]) {
    spi_bus_free(host(unit));
    opened[i] = false;
  }
}

int mspinel_spi_open(int unit, int sck, int copi, int cipo) {
  if (!valid_unit(unit)) return ESP_ERR_INVALID_ARG;
  if (!make_lock(slot(unit))) return ESP_ERR_NO_MEM;
  lock(unit);
  close_unit(unit);
  spi_bus_config_t cfg = {
    .sclk_io_num = sck,
    .mosi_io_num = copi,
    .miso_io_num = cipo,
    .quadwp_io_num = -1,
    .quadhd_io_num = -1,
    .max_transfer_sz = MSPINEL_SPI_CHUNK,
  };
  esp_err_t err = spi_bus_initialize(host(unit), &cfg, SPI_DMA_CH_AUTO);
  if (err == ESP_OK) opened[slot(unit)] = true;
  return unlock(unit, err);
}

int mspinel_spi_device(int unit, int frequency, int mode, int lsb_first, int cs) {
  if (frequency <= 0 || mode < 0 || mode > 3 || !lock(unit)) return ESP_ERR_INVALID_ARG;
  int i = slot(unit);
  if (!opened[i]) return unlock(unit, ESP_ERR_INVALID_STATE);
  if (devices[i]) {
    spi_bus_remove_device(devices[i]);
    devices[i] = NULL;
  }
  spi_device_interface_config_t cfg = {
    .mode = (uint8_t)mode,
    .clock_speed_hz = frequency,
    .spics_io_num = cs,
    .queue_size = 1,
    .flags = lsb_first ? SPI_DEVICE_BIT_LSBFIRST : 0,
  };
  esp_err_t err = spi_bus_add_device(host(unit), &cfg, &devices[i]);
  if (err != ESP_OK) devices[i] = NULL;
  return unlock(unit, err);
}

int mspinel_spi_transfer(int unit, const char *tx, void *rx, int len) {
  if (len < 0 || !lock(unit)) return ESP_ERR_INVALID_ARG;
  spi_device_handle_t dev = devices[slot(unit)];
  if (!dev) return unlock(unit, ESP_ERR_INVALID_STATE);
  bool split = len > MSPINEL_SPI_CHUNK;
  if (split) {
    esp_err_t err = spi_device_acquire_bus(dev, portMAX_DELAY);
    if (err != ESP_OK) return unlock(unit, err);
  }
  esp_err_t err = ESP_OK;
  for (int done = 0; done < len && err == ESP_OK;) {
    int n = len - done > MSPINEL_SPI_CHUNK ? MSPINEL_SPI_CHUNK : len - done;
    spi_transaction_t t = {
      .flags = done + n < len ? SPI_TRANS_CS_KEEP_ACTIVE : 0,
      .length = (size_t)n * 8,
      .tx_buffer = tx + done,
      .rx_buffer = rx ? (uint8_t *)rx + done : NULL,
    };
    err = spi_device_polling_transmit(dev, &t);
    done += n;
  }
  if (split) spi_device_release_bus(dev);
  return unlock(unit, err);
}
