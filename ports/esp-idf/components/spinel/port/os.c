/* mspinel_os.h on ESP-IDF, and its error names (mspinel_err.h) */
#include <stdio.h>
#include "esp_err.h"
#include "esp_heap_caps.h"
#include "esp_random.h"
#include "freertos/FreeRTOS.h"
#include "freertos/queue.h"
#include "freertos/semphr.h"
#include "freertos/task.h"
#include "mspinel_err.h"
#include "mspinel_os.h"

/* the C library's malloc and realloc themselves, whose names a VM takes */
void *heap_caps_malloc_default(size_t size);
void *heap_caps_realloc_default(void *ptr, size_t size);

static portMUX_TYPE lock = portMUX_INITIALIZER_UNLOCKED;

static TickType_t ticks_of(int timeout_ms) { return timeout_ms < 0 ? portMAX_DELAY : pdMS_TO_TICKS(timeout_ms); }

mspinel_thread mspinel_os_self(void) { return xTaskGetCurrentTaskHandle(); }

bool mspinel_os_thread_start(const char *name, void (*entry)(void *arg), void *arg, size_t stack_size, int priority,
                             int core) {
  if (priority < 1) priority = 1;
  if (priority >= configMAX_PRIORITIES) priority = configMAX_PRIORITIES - 1;
  /* ESP-IDF counts a stack in bytes */
  return xTaskCreatePinnedToCore(entry, name, (uint32_t)stack_size, arg, (UBaseType_t)priority, NULL,
                                 core < 0 ? tskNO_AFFINITY : (BaseType_t)core) == pdPASS;
}

_Noreturn void mspinel_os_thread_end(void) {
  vTaskDelete(NULL);
  __builtin_unreachable();
}

uintptr_t mspinel_os_stack_end(void) { return (uintptr_t)xTaskGetStackStart(NULL); }

size_t mspinel_os_stack_left(void) { return uxTaskGetStackHighWaterMark(NULL); }

int mspinel_os_core(void) { return (int)xPortGetCoreID(); }
int mspinel_os_core_count(void) { return portNUM_PROCESSORS; }

void mspinel_os_sleep_ms(int ms) {
  TickType_t ticks = pdMS_TO_TICKS(ms);
  vTaskDelay(ticks ? ticks : 1);
}

void mspinel_os_lock(void) { taskENTER_CRITICAL(&lock); }
void mspinel_os_unlock(void) { taskEXIT_CRITICAL(&lock); }

mspinel_sem *mspinel_os_sem_create(void) { return (mspinel_sem *)xSemaphoreCreateBinary(); }
bool mspinel_os_sem_take(mspinel_sem *sem, int timeout_ms) {
  return xSemaphoreTake((SemaphoreHandle_t)sem, ticks_of(timeout_ms)) == pdTRUE;
}
void mspinel_os_sem_give(mspinel_sem *sem) { xSemaphoreGive((SemaphoreHandle_t)sem); }

mspinel_queue *mspinel_os_queue_create(int capacity) {
  return (mspinel_queue *)xQueueCreate((UBaseType_t)capacity, sizeof(void *));
}
void mspinel_os_queue_delete(mspinel_queue *queue) { vQueueDelete((QueueHandle_t)queue); }
bool mspinel_os_queue_send(mspinel_queue *queue, void *item, int timeout_ms) {
  return xQueueSend((QueueHandle_t)queue, &item, ticks_of(timeout_ms)) == pdTRUE;
}
bool mspinel_os_queue_receive(mspinel_queue *queue, void **item, int timeout_ms) {
  return xQueueReceive((QueueHandle_t)queue, item, ticks_of(timeout_ms)) == pdTRUE;
}
int mspinel_os_queue_count(mspinel_queue *queue) { return (int)uxQueueMessagesWaiting((QueueHandle_t)queue); }

void *mspinel_os_malloc(size_t n) { return heap_caps_malloc_default(n); }
void *mspinel_os_realloc(void *ptr, size_t n) { return heap_caps_realloc_default(ptr, n); }
size_t mspinel_os_heap_free_size(void) { return heap_caps_get_free_size(MALLOC_CAP_8BIT); }

uint64_t mspinel_os_random(void) { return ((uint64_t)esp_random() << 32) | esp_random(); }

/* the C library's stdout, one for every thread */
void mspinel_os_console_end(void) { fflush(stdout); }

const char *mspinel_err_name(int err) { return esp_err_to_name(err); }
