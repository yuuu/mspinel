/* The firmware's heap (heap.c): what malloc, calloc, realloc and free are,
   and the figures packages/memory shows. */
#ifndef RPSPINEL_HEAP_H
#define RPSPINEL_HEAP_H
#include <stddef.h>

/* malloc, calloc and realloc as every VM's own (vm/vm.c) falls back on */
void *rpspinel_heap_malloc(size_t n);
void *rpspinel_heap_realloc(void *ptr, size_t n);
void rpspinel_heap_free(void *ptr);

typedef struct {
  size_t total;        /* bytes the heap has, its own headers included */
  size_t used;         /* bytes in blocks handed out, their headers included */
  size_t free;
  size_t minimum_free; /* the least there has been free since boot */
  size_t largest;      /* the largest malloc that would succeed */
} rpspinel_heap_info;
void rpspinel_heap_get_info(rpspinel_heap_info *info);
size_t rpspinel_heap_free_size(void);

#endif
