/* The contract of the memory package: memory.rb binds these. Each answers
   one figure, in bytes or a count. The heap is each port's
   (ports/<sdk>/memory.c); the rest, the calling program's own stack and
   GC, is memory.c for every port. */
#ifndef MSPINEL_MEMORY_H
#define MSPINEL_MEMORY_H
#include <stddef.h>

/* the regions of the heap: all that malloc draws on, and what of it is in
   the chip and in RAM outside (PSRAM; its figures are 0 without any) */
#define MSPINEL_MEM_ALL      0
#define MSPINEL_MEM_INTERNAL 1
#define MSPINEL_MEM_SPIRAM   2

#define MSPINEL_MEM_TOTAL        0
#define MSPINEL_MEM_FREE         1
#define MSPINEL_MEM_USED         2
#define MSPINEL_MEM_LARGEST_FREE 3
#define MSPINEL_MEM_MINIMUM_FREE 4 /* the least free since boot */

size_t mspinel_mem_heap(int region, int figure);

size_t mspinel_mem_stack_size(void);
/* in use at the caller, and the most ever in use */
size_t mspinel_mem_stack_used(void);
size_t mspinel_mem_stack_peak(void);
/* the depth at which a Ruby method raises SystemStackError; the whole
   stack when the check is off */
size_t mspinel_mem_stack_limit(void);

size_t mspinel_mem_gc_bytes(void);
size_t mspinel_mem_gc_threshold(void);
size_t mspinel_mem_gc_count(void);
size_t mspinel_mem_gc_full_count(void);

#endif
