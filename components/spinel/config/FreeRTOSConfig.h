/* FreeRTOS on both Cortex-M33 cores of the RP2350 (the RP2350_ARM_NTZ
   port), with picolibc's thread-local storage switched per task. */
#ifndef FREERTOS_CONFIG_H
#define FREERTOS_CONFIG_H

/* the two cores, one scheduler */
#define configNUMBER_OF_CORES           2
#define configUSE_CORE_AFFINITY         1
#define configRUN_MULTIPLE_PRIORITIES   1
#define configUSE_PASSIVE_IDLE_HOOK     0
#define configTICK_CORE                 0
#define configSUPPORT_PICO_SYNC_INTEROP 1
#define configSUPPORT_PICO_TIME_INTEROP 1

/* what the RP2350_ARM_NTZ port supports */
#define configENABLE_MPU                     0
#define configENABLE_TRUSTZONE               0
#define configRUN_FREERTOS_SECURE_ONLY       1
#define configENABLE_FPU                     1
#define configMAX_SYSCALL_INTERRUPT_PRIORITY 16

/* errno and the rest of picolibc's thread-local state are the task's: the
   SDK's pico_thread_local switches them on each core */
#define configUSE_PICOLIBC_TLS 1

#define configUSE_PREEMPTION                    1
#define configUSE_TIME_SLICING                  1
#define configUSE_TICKLESS_IDLE                 0
#define configUSE_IDLE_HOOK                     0
#define configUSE_TICK_HOOK                     0
#define configTICK_RATE_HZ                      ((TickType_t)1000)
#define configTICK_TYPE_WIDTH_IN_BITS           TICK_TYPE_WIDTH_32_BITS
#define configMAX_PRIORITIES                    32
#define configUSE_PORT_OPTIMISED_TASK_SELECTION 0
/* in words. The thread-local block is taken from the top of it. */
#define configMINIMAL_STACK_SIZE ((configSTACK_DEPTH_TYPE)512)
#define configSTACK_DEPTH_TYPE   uint32_t
#define configMAX_TASK_NAME_LEN  16
#define configIDLE_SHOULD_YIELD  1

#define configUSE_MUTEXES                   1
#define configUSE_RECURSIVE_MUTEXES         1
#define configUSE_COUNTING_SEMAPHORES       1
#define configUSE_TASK_NOTIFICATIONS        1
#define configQUEUE_REGISTRY_SIZE           0
#define configUSE_QUEUE_SETS                0
#define configMESSAGE_BUFFER_LENGTH_TYPE    size_t
#define configENABLE_BACKWARD_COMPATIBILITY 1
/* lwIP's sys_arch keeps a semaphore per thread in one */
#define configNUM_THREAD_LOCAL_STORAGE_POINTERS 5

/* pvPortMalloc is the firmware's one heap (port/heap.c) */
#define configSUPPORT_STATIC_ALLOCATION     1 /* locks.c's, made before the heap */
#define configKERNEL_PROVIDED_STATIC_MEMORY 1
#define configSUPPORT_DYNAMIC_ALLOCATION    1
#define configTOTAL_HEAP_SIZE               (128 * 1024) /* unused: no heap_N.c */

#define configCHECK_FOR_STACK_OVERFLOW 2
#define configUSE_MALLOC_FAILED_HOOK   0
#define configUSE_TRACE_FACILITY       1 /* vTaskGetInfo: a task's stack */
#define configGENERATE_RUN_TIME_STATS  0
#define configUSE_CO_ROUTINES          0

/* the SDK's async_context (the Wi-Fi driver, lwIP) posts through it */
#define configUSE_TIMERS             1
#define configTIMER_TASK_PRIORITY    (configMAX_PRIORITIES - 1)
#define configTIMER_QUEUE_LENGTH     10
#define configTIMER_TASK_STACK_DEPTH configMINIMAL_STACK_SIZE

#define INCLUDE_vTaskPrioritySet            1
#define INCLUDE_uxTaskPriorityGet           1
#define INCLUDE_vTaskDelete                 1
#define INCLUDE_vTaskSuspend                1
#define INCLUDE_vTaskDelayUntil             1
#define INCLUDE_vTaskDelay                  1
#define INCLUDE_xTaskGetSchedulerState      1
#define INCLUDE_xTaskGetCurrentTaskHandle   1
#define INCLUDE_uxTaskGetStackHighWaterMark 1
#define INCLUDE_xTaskGetIdleTaskHandle      1
#define INCLUDE_eTaskGetState               1
#define INCLUDE_xTimerPendFunctionCall      1
#define INCLUDE_xTaskAbortDelay             1
#define INCLUDE_xSemaphoreGetMutexHolder    1

/* heap.c takes its own lock; the SDK's, which picolibc's calloc holds by
   core number, does not survive a task switch */
#define PICO_USE_MALLOC_MUTEX 0

#ifndef __ASSEMBLER__
void rpspinel_assert_failed(const char *file, int line);
#define configASSERT(x)                                   \
  do {                                                    \
    if (!(x)) rpspinel_assert_failed(__FILE__, __LINE__); \
  } while (0)
#endif

#endif
