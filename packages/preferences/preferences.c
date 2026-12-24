/* The C half of preferences.rb: the log of prefs_log.c in the flash, 32 KB
   that end one sector before the flash does. The last sector is left alone:
   the block RP2350-E10 has picotool put in a UF2 is written there, and so
   erases it with every flashing.

   Programming or erasing takes the flash away from both cores, whose code
   runs from it, for as long as it lasts (a sector's erase, about 50 ms):
   the SDK's flash_safe_execute stops the other core meanwhile. */
#include <string.h>
#include "pico.h"
#include "hardware/flash.h"
#include "hardware/regs/addressmap.h"
#include "pico/flash.h"
#include "FreeRTOS.h"
#include "semphr.h"
#include "task.h"
#include "prefs_log.h"
#include "rpspinel_err.h"
#include "rpspinel_vm.h"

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

/* What a program keeps between calls (rpspinel_vm_local): two VMs may read
   at once, so neither the value nor the status can be a static */
typedef struct {
  int status; /* the last get_str's, for rpspinel_prefs_status */
  char value[PREFS_VALUE_MAX + 1];
} prefs_local;

static prefs_local *local(void) {
  static const char key;
  return rpspinel_vm_local(&key, sizeof(prefs_local), NULL);
}

static int code(int rc) {
  switch (rc) {
  case PREFS_OK: return PICO_OK;
  case PREFS_NOT_FOUND: return PICO_ERROR_NOT_FOUND;
  case PREFS_FULL: return PICO_ERROR_INSUFFICIENT_RESOURCES;
  default: return PICO_ERROR_IO;
  }
}

/* PICO_ERROR_NOT_PERMITTED when the firmware reaches into the log's flash */
int rpspinel_prefs_init(void) {
  if ((uintptr_t)__flash_binary_end > XIP_BASE + PREFS_START) return PICO_ERROR_NOT_PERMITTED;
  if (lock) return PICO_OK;
  SemaphoreHandle_t made = xSemaphoreCreateMutex();
  if (!made) return PICO_ERROR_INSUFFICIENT_RESOURCES;
  taskENTER_CRITICAL();
  bool first = !lock;
  if (first) lock = made;
  taskEXIT_CRITICAL();
  if (!first) vSemaphoreDelete(made);
  return PICO_OK;
}

/* What the last rpspinel_prefs_get_str found: PICO_OK,
   PICO_ERROR_NOT_FOUND or another error. Read it right after the call,
   from the same VM. */
int rpspinel_prefs_status(void) {
  prefs_local *l = local();
  return l ? l->status : PICO_ERROR_INSUFFICIENT_RESOURCES;
}

int rpspinel_prefs_not_found(void) { return PICO_ERROR_NOT_FOUND; }

/* The value of key in namespace ns, "" when there is none
   (rpspinel_prefs_status tells) */
const char *rpspinel_prefs_get_str(const char *ns, const char *key) {
  prefs_local *l = local();
  if (!l) return "";
  xSemaphoreTake(lock, portMAX_DELAY);
  l->status = code(prefs_get(ns, key, l->value));
  xSemaphoreGive(lock);
  return l->value;
}

static int set(const char *ns, const char *key, const char *value) {
  xSemaphoreTake(lock, portMAX_DELAY);
  int rc = code(prefs_set(ns, key, value));
  xSemaphoreGive(lock);
  return rc;
}

int rpspinel_prefs_set_str(const char *ns, const char *key, const char *value) {
  if (strlen(value) > PREFS_VALUE_MAX) return PICO_ERROR_INVALID_ARG;
  return set(ns, key, value);
}

/* PICO_OK also when there was no such key */
int rpspinel_prefs_erase(const char *ns, const char *key) { return set(ns, key, NULL); }
