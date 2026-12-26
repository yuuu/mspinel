/* mspinel_machine.h on the Pico SDK */
#include <stdio.h>
#include "pico.h"
#include "hardware/watchdog.h"
#include "pico/unique_id.h"
#include "FreeRTOS.h"
#include "task.h"
#include "mspinel_machine.h"

/* USB is given a moment to carry what was printed. */
void mspinel_machine_reset(void) {
  fflush(stdout);
  vTaskDelay(pdMS_TO_TICKS(20));
  watchdog_reboot(0, 0, 0);
  for (;;) tight_loop_contents();
}

/* the board's serial number, 16 digits (the flash chip's, or the RP2350's
   own) */
const char *mspinel_machine_unique_id(void) {
  static char id[2 * PICO_UNIQUE_BOARD_ID_SIZE_BYTES + 1]; /* the same for every program */
  pico_get_unique_board_id_string(id, sizeof id);
  return id;
}
