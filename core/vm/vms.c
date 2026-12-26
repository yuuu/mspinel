/* The Ruby VMs: the table of them, the threads they run on, and
   what the C linked once for the whole firmware (the port, the packages'
   C) reaches the calling program's VM through (mspinel_vm.h).

   Linked once: main.c starts the main program through it, and task.rb
   (packages/task) starts the others and waits for them. Each VM's own
   side, compiled into its object, is vm.c. */
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "mspinel_os.h"
#include "mspinel_vm.h"

/* a block of mspinel_vm_local */
typedef struct vm_local {
  struct vm_local *next;
  const void *key;
  void (*fini)(void *block);
  max_align_t data[];
} vm_local;

typedef struct {
  mspinel_thread thread;
  mspinel_vm vm;            /* filled in by the VM as it starts (vm.c) */
  vm_local *locals;         /* only the VM's own thread touches them */
  mspinel_sem *done;   /* given when the VM has returned */
  unsigned stack_size;
  int state;
  int status;
} vm_slot;

static vm_slot *slots;
static unsigned running;

static int valid(int id) { return id >= 0 && id < mspinel_vm_def_count; }

int mspinel_task_init(void) {
  slots = calloc((size_t)mspinel_vm_def_count, sizeof *slots);
  if (!slots) return -1;
  for (int i = 0; i < mspinel_vm_def_count; i++)
    if (!(slots[i].done = mspinel_os_sem_create())) return -1;
  return 0;
}

unsigned mspinel_task_running(void) { return running; }

/* how many VMs the firmware carries */
int mspinel_task_count(void) { return mspinel_vm_def_count; }

/* VM id's name ("main", or the task's file name), "" for no such VM */
const char *mspinel_task_name(int id) { return valid(id) ? mspinel_vm_defs[id].name : ""; }

/* the VM called name, or -1 */
int mspinel_task_find(const char *name) {
  for (int i = 0; i < mspinel_vm_def_count; i++)
    if (strcmp(mspinel_vm_defs[i].name, name) == 0) return i;
  return -1;
}

/* the VM running on the calling thread, or -1 */
int mspinel_task_self(void) {
  mspinel_thread me = mspinel_os_self();
  for (int i = 0; i < mspinel_vm_def_count; i++)
    if (slots[i].thread == me && slots[i].state == MSPINEL_TASK_RUNNING) return i;
  return -1;
}

const mspinel_vm *mspinel_vm_current(void) {
  int id = mspinel_task_self();
  return id < 0 ? NULL : &slots[id].vm;
}

void mspinel_ffi_bin_len(int len) {
  const mspinel_vm *vm = mspinel_vm_current();
  if (vm && vm->ffi_bin_len) *vm->ffi_bin_len = len;
}

void *mspinel_vm_local(const void *key, size_t size, void (*fini)(void *block)) {
  int id = mspinel_task_self();
  if (id < 0) return NULL;
  for (vm_local *l = slots[id].locals; l; l = l->next)
    if (l->key == key) return l->data;
  vm_local *l = calloc(1, sizeof *l + size);
  if (!l) return NULL;
  l->key = key;
  l->fini = fini;
  l->next = slots[id].locals;
  slots[id].locals = l;
  return l->data;
}

/* MSPINEL_TASK_IDLE (never started), _RUNNING or _FINISHED; -1 for no
   such VM */
int mspinel_task_state(int id) { return valid(id) ? slots[id].state : -1; }

/* the exit status of a finished VM */
int mspinel_task_status(int id) { return valid(id) ? slots[id].status : -1; }

void mspinel_task_pressure(void) {
  for (int i = 0; i < mspinel_vm_def_count; i++) {
    size_t *t = slots[i].vm.gc_threshold;
    if (t && slots[i].state == MSPINEL_TASK_RUNNING) *t = 0;
  }
}

/* the lines the tests look for (tools/) around the main
   program, with MSPINEL_TEST_MARKERS. Each starts a line of its own:
   the newline before the end marker is not the program's. */
#define MSPINEL_TEST_BEGIN "=== rpspinel test begin ==="
#define MSPINEL_TEST_END   "=== rpspinel test end, status"

static void vm_thread(void *arg) {
  int id = (int)(intptr_t)arg;
  const mspinel_vm_def *def = &mspinel_vm_defs[id];
  vm_slot *s = &slots[id];
  /* set here, before any Ruby runs: on two cores the thread can be running
     before mspinel_os_thread_start has returned to its creator */
  s->thread = mspinel_os_self();
#if MSPINEL_TEST_MARKERS
  if (id == 0) {
    printf("\n" MSPINEL_TEST_BEGIN "\n");
    fflush(stdout);
  }
#endif
  int rc = def->run(&s->vm, def->name, s->stack_size);
#if MSPINEL_TEST_MARKERS
  if (id == 0) printf("\n" MSPINEL_TEST_END " %d\n", rc);
#endif
  /* what the packages kept for the program */
  while (s->locals) {
    vm_local *next = s->locals->next;
    if (s->locals->fini) s->locals->fini(s->locals->data);
    free(s->locals);
    s->locals = next;
  }
  /* the main VM's line as it always was; the others' carry their name */
  printf("%s%s%sspinel_main returned %d (stack left %u bytes, free heap %u bytes)\n", id ? "[" : "",
         id ? def->name : "", id ? "] " : "", rc, (unsigned)mspinel_os_stack_left(),
         (unsigned)mspinel_os_heap_free_size());
  mspinel_os_console_end();
  mspinel_os_lock();
  s->status = rc;
  s->state = MSPINEL_TASK_FINISHED;
  s->thread = NULL;
  s->vm = (mspinel_vm){ 0 };
  running--;
  mspinel_os_unlock();
  mspinel_os_sem_give(s->done);
  mspinel_os_thread_end();
}

int mspinel_task_start(int id, int core, int priority, int stack_size) {
  if (!valid(id)) return -1;
  if (core < -1 || core >= mspinel_os_core_count()) return -3;
  vm_slot *s = &slots[id];
  mspinel_os_lock();
  int was = s->state;
  if (was == MSPINEL_TASK_IDLE) {
    s->state = MSPINEL_TASK_RUNNING;
    running++;
  }
  mspinel_os_unlock();
  if (was != MSPINEL_TASK_IDLE) return -2;
  s->stack_size = (unsigned)stack_size;
  if (!mspinel_os_thread_start(mspinel_vm_defs[id].name, vm_thread, (void *)(intptr_t)id, (size_t)stack_size, priority,
                               core)) {
    mspinel_os_lock();
    s->state = MSPINEL_TASK_IDLE;
    running--;
    mspinel_os_unlock();
    return -4;
  }
  return 0;
}

/* Waits for VM id to finish, timeout_ms at most (-1: forever). Answers 1
   when it has finished, 0 when the time ran out, -1 when it never
   started, -2 when it is the calling VM itself. */
int mspinel_task_wait(int id, int timeout_ms) {
  if (!valid(id)) return -1;
  vm_slot *s = &slots[id];
  if (s->state == MSPINEL_TASK_IDLE) return -1;
  if (s->state == MSPINEL_TASK_FINISHED) return 1;
  if (s->thread == mspinel_os_self()) return -2;
  if (!mspinel_os_sem_take(s->done, timeout_ms)) return 0;
  mspinel_os_sem_give(s->done);   /* for every other waiter */
  return 1;
}
