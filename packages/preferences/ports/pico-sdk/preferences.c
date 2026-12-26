/* mspinel_preferences.h on the RP2350: the log of prefs_log.c in the flash, 32 KB
   that end one sector before the flash does. The last sector is left alone:
   the block RP2350-E10 has picotool put in a UF2 is written there, and so
   erases it with every flashing.

   Programming or erasing takes the flash away from both cores, whose code
   runs from it, for as long as it lasts (a sector's erase, about 50 ms):
   the SDK's flash_safe_execute stops the other core meanwhile. */
#include "pico.h"
#include "hardware/flash.h"
#include "hardware/regs/addressmap.h"
#include "pico/flash.h"
#include "FreeRTOS.h"
#include "semphr.h"
#include "task.h"
#include "prefs_log.h"
#include "mspinel_err.h"
#include "mspinel_preferences.h"

_Static_assert(PREFS_NAME_MAX == MSPINEL_PREFS_NAME_MAX && PREFS_VALUE_MAX == MSPINEL_PREFS_VALUE_MAX,
               "the log keeps what the contract promises");

#define PREFS_START (PICO_FLASH_SIZE_BYTES - FLASH_SECTOR_SIZE - PREFS_SIZE)
#define LOCKOUT_MS  1000

extern char __flash_binary_end[]; /* the linker script's */
static SemaphoreHandle_t lock;

typedef struct {
  uint32_t offset, size;
  const uint8_t *page; /* NULL: erase */
} flash_job;

/* runs from RAM, as all it calls does, alone on the chip */
static void __no_inline_not_in_flash_func(do_job)(void *arg) {
  flash_job *job = arg;
  if (job->page) flash_range_program(job->offset, job->page, job->size);
  else flash_range_erase(job->offset, job->size);
}

/* The task keeps to its core meanwhile, as flash_safe_execute takes it to. */
static int run(flash_job job) {
  UBaseType_t cores = vTaskCoreAffinityGet(NULL);
  taskENTER_CRITICAL();
  vTaskCoreAffinitySet(NULL, (UBaseType_t)1 << get_core_num());
  taskEXIT_CRITICAL();
  int rc = flash_safe_execute(do_job, &job, LOCKOUT_MS);
  vTaskCoreAffinitySet(NULL, cores);
  return rc == PICO_OK ? 0 : PREFS_FAILED;
}

int prefs_flash_erase(uint32_t offset, uint32_t size) {
  /* a sector a time: the other core and the interrupts get a turn between */
  for (uint32_t done = 0; done < size; done += PREFS_SECTOR) {
    int rc = run((flash_job){ PREFS_START + offset + done, PREFS_SECTOR, NULL });
    if (rc != 0) return rc;
  }
  return 0;
}

int prefs_flash_program(uint32_t offset, const uint8_t page[PREFS_PAGE]) {
  return run((flash_job){ PREFS_START + offset, PREFS_PAGE, page });
}

const uint8_t *prefs_flash(void) { return (const uint8_t *)XIP_BASE + PREFS_START; }

static int result(int rc) {
  switch (rc) {
  case PREFS_OK: return 0;
  case PREFS_NOT_FOUND: return MSPINEL_PREFS_NOT_FOUND;
  case PREFS_FULL: return mspinel_fail(PICO_ERROR_INSUFFICIENT_RESOURCES, "the 16 KB for them are full");
  default: return mspinel_fail(PICO_ERROR_IO, "the flash could not be written");
  }
}

int mspinel_prefs_init(void) {
  if ((uintptr_t)__flash_binary_end > XIP_BASE + PREFS_START)
    return mspinel_fail(PICO_ERROR_NOT_PERMITTED, "the firmware reaches into their place in the flash");
  if (lock) return 0;
  SemaphoreHandle_t made = xSemaphoreCreateMutex();
  if (!made) return mspinel_fail(PICO_ERROR_INSUFFICIENT_RESOURCES, "out of memory");
  taskENTER_CRITICAL();
  bool first = !lock;
  if (first) lock = made;
  taskEXIT_CRITICAL();
  if (!first) vSemaphoreDelete(made);
  return 0;
}

int mspinel_prefs_read(const char *ns, const char *key, char *value) {
  xSemaphoreTake(lock, portMAX_DELAY);
  int rc = prefs_get(ns, key, value);
  xSemaphoreGive(lock);
  return result(rc);
}

int mspinel_prefs_write(const char *ns, const char *key, const char *value) {
  xSemaphoreTake(lock, portMAX_DELAY);
  int rc = prefs_set(ns, key, value);
  xSemaphoreGive(lock);
  return result(rc);
}
