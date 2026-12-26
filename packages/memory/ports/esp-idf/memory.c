/* mspinel_memory.h's heap on ESP-IDF */
#include "esp_heap_caps.h"
#include "mspinel_memory.h"

static uint32_t caps_of(int region) {
  switch (region) {
  case MSPINEL_MEM_INTERNAL: return MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT;
  case MSPINEL_MEM_SPIRAM: return MALLOC_CAP_SPIRAM;
  default: return MALLOC_CAP_8BIT;
  }
}

size_t mspinel_mem_heap(int region, int figure) {
  multi_heap_info_t info;
  uint32_t caps = caps_of(region);
  heap_caps_get_info(&info, caps);
  switch (figure) {
  case MSPINEL_MEM_TOTAL: return heap_caps_get_total_size(caps);
  case MSPINEL_MEM_FREE: return info.total_free_bytes;
  case MSPINEL_MEM_USED: return info.total_allocated_bytes;
  case MSPINEL_MEM_LARGEST_FREE: return info.largest_free_block;
  default: return info.minimum_free_bytes;
  }
}
