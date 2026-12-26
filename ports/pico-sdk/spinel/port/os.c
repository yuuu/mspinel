/* mspinel_os.h on FreeRTOS (SMP) and the Pico SDK */
#include "pico/rand.h"
#include "FreeRTOS.h"
#include "queue.h"
#include "semphr.h"
#include "task.h"
#include "console.h"
#include "heap.h"
#include "mspinel_os.h"

static TickType_t ticks_of(int timeout_ms) { return timeout_ms < 0 ? portMAX_DELAY : pdMS_TO_TICKS(timeout_ms); }

mspinel_thread mspinel_os_self(void) { return xTaskGetCurrentTaskHandle(); }

bool mspinel_os_thread_start(const char *name, void (*entry)(void *arg), void *arg, size_t stack_size, int priority,
                             int core) {
  if (priority < 1) priority = 1;
  if (priority >= configMAX_PRIORITIES) priority = configMAX_PRIORITIES - 1;
  /* FreeRTOS counts a stack in words */
  return xTaskCreateAffinitySet(entry, name, (uint32_t)(stack_size / sizeof(StackType_t)), arg, (UBaseType_t)priority,
                                core < 0 ? tskNO_AFFINITY : (UBaseType_t)1 << core, NULL) == pdPASS;
}

_Noreturn void mspinel_os_thread_end(void) {
  vTaskDelete(NULL);
  __builtin_unreachable();
}

uintptr_t mspinel_os_stack_end(void) {
  TaskStatus_t st;
  vTaskGetInfo(NULL, &st, pdFALSE, eRunning);
  return (uintptr_t)st.pxStackBase;
}

size_t mspinel_os_stack_left(void) { return uxTaskGetStackHighWaterMark(NULL) * sizeof(StackType_t); }

int mspinel_os_core(void) { return (int)get_core_num(); }
int mspinel_os_core_count(void) { return configNUMBER_OF_CORES; }

void mspinel_os_sleep_ms(int ms) {
  TickType_t ticks = pdMS_TO_TICKS(ms);
  vTaskDelay(ticks ? ticks : 1);
}

void mspinel_os_lock(void) { taskENTER_CRITICAL(); }
void mspinel_os_unlock(void) { taskEXIT_CRITICAL(); }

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

void *mspinel_os_malloc(size_t n) { return mspinel_heap_malloc(n); }
void *mspinel_os_realloc(void *ptr, size_t n) { return mspinel_heap_realloc(ptr, n); }
size_t mspinel_os_heap_free_size(void) { return mspinel_heap_free_size(); }

uint64_t mspinel_os_random(void) { return get_rand_64(); }

void mspinel_os_console_end(void) { mspinel_console_end(); }
