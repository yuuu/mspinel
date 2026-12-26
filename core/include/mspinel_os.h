/* What core/ and the packages' common C ask of the RTOS and the C library
   under them. Each port implements it (ports/<sdk>/), and nothing in core/
   names an RTOS or an SDK.

   Timeouts are in milliseconds, -1 for ever. */
#ifndef MSPINEL_OS_H
#define MSPINEL_OS_H
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

/* ---- threads ---- */

/* a thread, as its own mspinel_os_self() names it */
typedef void *mspinel_thread;

mspinel_thread mspinel_os_self(void);

/* Runs entry(arg) on a thread of its own with stack_size bytes of stack,
   on one core or any (-1). entry ends with mspinel_os_thread_end. priority
   counts from 1, the least urgent; one past the RTOS's most is its most.
   False when there is no memory for it. */
bool mspinel_os_thread_start(const char *name, void (*entry)(void *arg), void *arg, size_t stack_size, int priority,
                             int core);

/* Ends the calling thread; its stack is freed, at once or a little later. */
_Noreturn void mspinel_os_thread_end(void);

/* The calling thread's stack grows down to this address. */
uintptr_t mspinel_os_stack_end(void);

/* the least the calling thread has had left of its stack, in bytes */
size_t mspinel_os_stack_left(void);

/* the core the calling thread is on now, and how many there are */
int mspinel_os_core(void);
int mspinel_os_core_count(void);

/* other threads run meanwhile; at least one tick */
void mspinel_os_sleep_ms(int ms);

/* ---- between threads ---- */

/* Keeps every other thread, on any core, out of the few instructions up to
   mspinel_os_unlock. Nothing in between may block, allocate or print. */
void mspinel_os_lock(void);
void mspinel_os_unlock(void);

/* a binary semaphore, made taken; NULL out of memory */
typedef struct mspinel_sem mspinel_sem;
mspinel_sem *mspinel_os_sem_create(void);
bool mspinel_os_sem_take(mspinel_sem *sem, int timeout_ms);
void mspinel_os_sem_give(mspinel_sem *sem);

/* a queue of pointers, first in, first out; NULL out of memory */
typedef struct mspinel_queue mspinel_queue;
mspinel_queue *mspinel_os_queue_create(int capacity);
void mspinel_os_queue_delete(mspinel_queue *queue);
bool mspinel_os_queue_send(mspinel_queue *queue, void *item, int timeout_ms);
bool mspinel_os_queue_receive(mspinel_queue *queue, void **item, int timeout_ms);
int mspinel_os_queue_count(mspinel_queue *queue);

/* ---- the rest ---- */

/* The heap under every VM's own malloc and realloc (core/vm/vm.c), whose
   blocks the C library's free takes. NULL when there is no room. */
void *mspinel_os_malloc(size_t n);
void *mspinel_os_realloc(void *ptr, size_t n);
size_t mspinel_os_heap_free_size(void);

uint64_t mspinel_os_random(void);

/* Shows what the calling thread has printed, which is about to end. */
void mspinel_os_console_end(void);

#endif
