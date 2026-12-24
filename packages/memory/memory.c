/* The heap, the Ruby task's stack and Spinel's GC as numbers, for
   memory.rb. Every function answers one figure in bytes (or a count), so
   the Ruby side binds them with plain ffi_func. The stack and the GC are
   the calling program's VM's (rpspinel_vm.h). */
#include <stddef.h>
#include <stdint.h>
#include "FreeRTOS.h"
#include "task.h"
#include "heap.h"
#include "rpspinel_vm.h"

static const rpspinel_vm none;

/* the calling program's VM; all zeros outside one */
static const rpspinel_vm *vm(void) {
  const rpspinel_vm *v = rpspinel_vm_current();
  return v ? v : &none;
}

/* ---- the heap ---- */

/* what: 0 total, 1 free, 2 allocated, 3 largest free block, 4 the least
   free since boot (port/heap.c) */
size_t rpspinel_mem_heap(int what) {
  rpspinel_heap_info info;
  rpspinel_heap_get_info(&info);
  switch (what) {
  case 0: return info.total;
  case 1: return info.free;
  case 2: return info.used;
  case 3: return info.largest;
  default: return info.minimum_free;
  }
}

/* ---- the Ruby task's stack (it grows down from start + size) ---- */

/* where it starts: the lowest address */
static uintptr_t stack_start(void) {
  TaskStatus_t st;
  vTaskGetInfo(NULL, &st, pdFALSE, eRunning);
  return (uintptr_t)st.pxStackBase;
}

size_t rpspinel_mem_stack_size(void) { return vm()->stack_size; }

/* bytes in use at the caller: from the top of the stack to this frame */
size_t rpspinel_mem_stack_used(void) {
  uintptr_t top = stack_start() + vm()->stack_size;
  return top - (uintptr_t)__builtin_frame_address(0);
}

/* the most ever in use, from FreeRTOS's high-water mark (in words) */
size_t rpspinel_mem_stack_peak(void) {
  return vm()->stack_size - uxTaskGetStackHighWaterMark(NULL) * sizeof(StackType_t);
}

/* the depth at which a Ruby method raises SystemStackError; the whole
   stack when the check is off (RPSPINEL_STACK_CHECK) */
size_t rpspinel_mem_stack_limit(void) {
  const rpspinel_vm *v = vm();
  uintptr_t limit = v->stack_limit ? v->stack_limit() : 0;
  uintptr_t start = stack_start();
  if (!limit) return v->stack_size;
  return start + v->stack_size - limit;
}

/* ---- Spinel's GC ---- */

size_t rpspinel_mem_gc_bytes(void) { return vm()->gc_bytes ? *vm()->gc_bytes : 0; }
size_t rpspinel_mem_gc_threshold(void) { return vm()->gc_threshold ? *vm()->gc_threshold : 0; }
size_t rpspinel_mem_gc_count(void) { return vm()->gc_collections ? (size_t)*vm()->gc_collections : 0; }
size_t rpspinel_mem_gc_full_count(void) { return vm()->gc_fulls ? (size_t)*vm()->gc_fulls : 0; }
