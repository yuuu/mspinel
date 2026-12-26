#include "radio.h"
#include "pico/error.h"
#include "mspinel_err.h"

#if MSPINEL_HAS_WIFI
#include "cyw43.h"
#include "pico/async_context.h"
#include "pico/cyw43_driver.h"
#include "FreeRTOS.h"
#include "semphr.h"
#include "task.h"
#include "net.h"

int mspinel_radio_init(void) {
  static volatile int state; /* 0 not started, 1 starting, 2 up */
  static volatile int failed;
  taskENTER_CRITICAL();
  int was = state;
  if (was == 0) state = 1;
  taskEXIT_CRITICAL();
  if (was == 0) {
    int err = PICO_OK;
    if (mspinel_net_init() != 0) {
      err = PICO_ERROR_INSUFFICIENT_RESOURCES;
    } else if (!cyw43_driver_init(mspinel_net_context())) {
      err = PICO_ERROR_IO;
    } else {
      /* the driver first talks to the chip when it is asked for something */
      uint8_t mac[6];
      if (cyw43_gpio_set(&cyw43_state, 0, false) != 0 || cyw43_wifi_get_mac(&cyw43_state, 0, mac) != 0) {
        cyw43_driver_deinit(mspinel_net_context());
        err = PICO_ERROR_IO;
      }
    }
    failed = err;
    state = err == PICO_OK ? 2 : 0; /* another call tries again */
    return err;
  }
  while (state == 1) vTaskDelay(1);
  return state == 2 ? PICO_OK : failed;
}

#else

int mspinel_radio_init(void) { return PICO_ERROR_NOT_FOUND; }

#endif
