/* picolibc's locks (its <sys/lock.h>), which it leaves empty for a single
   thread: here two programs are in the C library at once, and a FILE's
   buffer or the list of exit handlers must not be changed by both. All of
   them are FreeRTOS recursive mutexes; picolibc's own is made before the
   scheduler starts. */
#include <sys/lock.h>
#include "pico.h"
#include "FreeRTOS.h"
#include "semphr.h"
#include "task.h"

struct __lock {
  SemaphoreHandle_t mutex;
  StaticSemaphore_t memory;
};

struct __lock __lock___libc_recursive_mutex;

static void __attribute__((constructor)) make_libc_lock(void) {
  struct __lock *l = &__lock___libc_recursive_mutex;
  l->mutex = xSemaphoreCreateRecursiveMutexStatic(&l->memory);
}

/* before the scheduler runs there is one thread, and no task to own a mutex */
static bool alone(void) { return xTaskGetSchedulerState() == taskSCHEDULER_NOT_STARTED; }

void __retarget_lock_init_recursive(_LOCK_T *lock) {
  struct __lock *l = pvPortMalloc(sizeof *l);
  if (l) l->mutex = xSemaphoreCreateRecursiveMutexStatic(&l->memory);
  *lock = l; /* NULL, with no room left: a lock that does not lock */
}

void __retarget_lock_close_recursive(_LOCK_T l) {
  if (!l) return;
  vSemaphoreDelete(l->mutex);
  vPortFree(l);
}

void __retarget_lock_acquire_recursive(_LOCK_T l) {
  if (l && !alone()) xSemaphoreTakeRecursive(l->mutex, portMAX_DELAY);
}

void __retarget_lock_release_recursive(_LOCK_T l) {
  if (l && !alone()) xSemaphoreGiveRecursive(l->mutex);
}

void __retarget_lock_init(_LOCK_T *lock) { __retarget_lock_init_recursive(lock); }
void __retarget_lock_close(_LOCK_T l) { __retarget_lock_close_recursive(l); }
void __retarget_lock_acquire(_LOCK_T l) { __retarget_lock_acquire_recursive(l); }
void __retarget_lock_release(_LOCK_T l) { __retarget_lock_release_recursive(l); }
