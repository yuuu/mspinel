/* mspinel_memory.h: the calling program's stack, which grows down from its
   end + size, and Spinel's GC (mspinel_vm.h) */
#include <stdint.h>
#include "mspinel_memory.h"
#include "mspinel_os.h"
#include "mspinel_vm.h"

static const mspinel_vm none;

/* the calling program's VM; all zeros outside one */
static const mspinel_vm *vm(void) {
  const mspinel_vm *v = mspinel_vm_current();
  return v ? v : &none;
}

size_t mspinel_mem_stack_size(void) { return vm()->stack_size; }

size_t mspinel_mem_stack_used(void) {
  uintptr_t top = mspinel_os_stack_end() + vm()->stack_size;
  return top - (uintptr_t)__builtin_frame_address(0);
}

size_t mspinel_mem_stack_peak(void) { return vm()->stack_size - mspinel_os_stack_left(); }

size_t mspinel_mem_stack_limit(void) {
  const mspinel_vm *v = vm();
  uintptr_t limit = v->stack_limit ? v->stack_limit() : 0;
  if (!limit) return v->stack_size;
  return mspinel_os_stack_end() + v->stack_size - limit;
}

size_t mspinel_mem_gc_bytes(void) { return vm()->gc_bytes ? *vm()->gc_bytes : 0; }
size_t mspinel_mem_gc_threshold(void) { return vm()->gc_threshold ? *vm()->gc_threshold : 0; }
size_t mspinel_mem_gc_count(void) { return vm()->gc_collections ? (size_t)*vm()->gc_collections : 0; }
size_t mspinel_mem_gc_full_count(void) { return vm()->gc_fulls ? (size_t)*vm()->gc_fulls : 0; }
