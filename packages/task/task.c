/* The C half of task.rb, linked once for the whole firmware: the calling
   thread's core, and Task::Queue. The table of VMs that Task starts and
   waits for is core's (core/vm/vms.c, mspinel_vm.h).

   Task::Queue: named queues between the VMs, the process's one table,
   which every VM reaches by name. A message is a copy of a String's
   bytes, malloc'd by the sender and freed by the receiver, so no VM ever
   holds another's object. The RTOS's queues of message pointers
   (mspinel_os.h) carry them. */
#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include "mspinel_os.h"
#include "mspinel_vm.h"

/* Task */

/* the core the calling thread is on now (an unpinned one can move) */
int mspinel_task_core(void) { return mspinel_os_core(); }

/* Task::Queue */

/* a message: a copy of a String's bytes */
typedef struct {
  size_t len;
  int utf8;       /* the sender's String was UTF-8, not binary */
  char data[];
} mspinel_msg;

#define QUEUE_MAX      8
#define QUEUE_NAME_MAX 24

static struct {
  char name[QUEUE_NAME_MAX];
  mspinel_queue *q;
} queues[QUEUE_MAX];

/* The queue called name, made with room for capacity messages if there is
   none yet. Answers its id, or -1 when the name is too long, -2 when
   every slot is taken, -3 out of memory. */
int mspinel_queue_open(const char *name, int capacity) {
  if (strlen(name) >= QUEUE_NAME_MAX) return -1;
  for (int i = 0; i < QUEUE_MAX; i++)
    if (queues[i].q && strcmp(queues[i].name, name) == 0) return i;
  if (capacity < 1) capacity = 1;
  /* made outside the lock, which must not wrap an allocation; a VM that
     made the same queue at the same moment keeps its own and this one
     goes */
  mspinel_queue *q = mspinel_os_queue_create(capacity);
  if (!q) return -3;
  int id = -2;
  mspinel_os_lock();
  for (int i = 0; i < QUEUE_MAX && id < 0; i++)
    if (queues[i].q && strcmp(queues[i].name, name) == 0) id = i;
  int made = id < 0;
  for (int i = 0; i < QUEUE_MAX && id < 0; i++)
    if (!queues[i].q) {
      strcpy(queues[i].name, name);
      queues[i].q = q;
      id = i;
    }
  mspinel_os_unlock();
  if (!made || id < 0) mspinel_os_queue_delete(q);
  return id;
}

/* Copies n bytes (a UTF-8 String when utf8) onto queue id, waiting
   timeout_ms at most while it is full (-1: forever). Answers 1, 0 when the
   time ran out, -1 no such queue, -3 out of memory. */
int mspinel_queue_send(int id, const char *bytes, size_t n, int utf8, int timeout_ms) {
  if (id < 0 || id >= QUEUE_MAX || !queues[id].q) return -1;
  mspinel_msg *m = malloc(sizeof *m + n);
  if (!m) return -3;
  m->len = n;
  m->utf8 = utf8 != 0;
  memcpy(m->data, bytes, n);
  if (!mspinel_os_queue_send(queues[id].q, m, timeout_ms)) {
    free(m);
    return 0;
  }
  return 1;
}

/* The receiving VM's last message, which its next receive frees (or the
   end of its program, with its other mspinel_vm_local blocks) */
static void free_last_msg(void *block) {
  mspinel_msg **last = block;
  free(*last);
  *last = NULL;
}

static mspinel_msg **last_msg(void) {
  static const char key;
  return mspinel_vm_local(&key, sizeof(mspinel_msg *), free_last_msg);
}

/* The next message's bytes on queue id, waiting timeout_ms at most (-1:
   forever), as a :binstr return; "" when the time ran out, and then
   mspinel_queue_got answers 0. */
const char *mspinel_queue_receive(int id, int timeout_ms) {
  mspinel_msg **last = last_msg();
  if (!last) {
    mspinel_ffi_bin_len(0);
    return "";
  }
  free_last_msg(last);
  void *m;
  if (id >= 0 && id < QUEUE_MAX && queues[id].q && mspinel_os_queue_receive(queues[id].q, &m, timeout_ms)) *last = m;
  mspinel_ffi_bin_len(*last ? (int)(*last)->len : 0);
  return *last ? (*last)->data : "";
}

/* 1 when the last receive got a message, 0 when its time ran out */
int mspinel_queue_got(void) {
  mspinel_msg **last = last_msg();
  return last && *last;
}

/* 1 when that message was sent from a UTF-8 String */
int mspinel_queue_utf8(void) {
  mspinel_msg **last = last_msg();
  return last && *last && (*last)->utf8;
}

/* how many messages are waiting */
int mspinel_queue_size(int id) {
  if (id < 0 || id >= QUEUE_MAX || !queues[id].q) return 0;
  return mspinel_os_queue_count(queues[id].q);
}
