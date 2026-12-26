/* The board's timing. Machine.sleep is nanosleep, which the port builds on
   a timer alarm (ports/pico-sdk/spinel/port/sp_pico.c): the task blocks, other
   tasks run, and it wakes at the microsecond. */
#include <stdio.h>
#include <time.h>
#include "pico.h"
#include "hardware/watchdog.h"
#include "pico/unique_id.h"
#include "FreeRTOS.h"
#include "task.h"

void mspinel_machine_sleep(double seconds) {
  struct timespec ts;
  ts.tv_sec = (time_t)seconds;
  ts.tv_nsec = (long)((seconds - (double)ts.tv_sec) * 1e9 + 0.5);
  if (ts.tv_nsec >= 1000000000L) {
    ts.tv_sec++;
    ts.tv_nsec -= 1000000000L;
  }
  nanosleep(&ts, NULL);
}

/* Restarts the chip: the console's output is flushed first, and USB given
   a moment to carry it. */
void mspinel_machine_reset(void) {
  fflush(stdout);
  vTaskDelay(pdMS_TO_TICKS(20));
  watchdog_reboot(0, 0, 0);
  for (;;) tight_loop_contents();
}

/* the board's serial number, 16 hexadecimal digits (the flash chip's, or
   the RP2350's own) */
const char *mspinel_machine_unique_id(void) {
  static char id[2 * PICO_UNIQUE_BOARD_ID_SIZE_BYTES + 1]; /* the same for every program */
  pico_get_unique_board_id_string(id, sizeof id);
  return id;
}
