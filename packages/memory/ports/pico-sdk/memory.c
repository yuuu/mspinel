/* mspinel_memory.h's heap on the RP2350: one, in the chip (port/heap.c) */
#include "heap.h"
#include "mspinel_memory.h"

size_t mspinel_mem_heap(int region, int figure) {
  if (region == MSPINEL_MEM_SPIRAM) return 0;
  mspinel_heap_info info;
  mspinel_heap_get_info(&info);
  switch (figure) {
  case MSPINEL_MEM_TOTAL: return info.total;
  case MSPINEL_MEM_FREE: return info.free;
  case MSPINEL_MEM_USED: return info.used;
  case MSPINEL_MEM_LARGEST_FREE: return info.largest;
  default: return info.minimum_free;
  }
}
