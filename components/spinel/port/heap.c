/* The one heap every program, FreeRTOS and lwIP draw on, in place of
   picolibc's malloc.

   Spinel mallocs every object, and a collection frees them by the
   thousand. picolibc keeps one free list sorted by address, which each
   malloc and free walks from its start, so a sweep took time quadratic in
   the garbage. Here a free block is on one of 208 lists by its size (two
   levels, as in TLSF): malloc finds a list with a block large enough from
   two bitmaps, free joins the block with its free neighbours, and neither
   walks anything.

   A block is preceded by one word, its size and two flags; a free one
   also ends with its size, so that the block after it can find its start.
   That word belongs to the free block: in use, its bytes are the
   program's.

   Both cores allocate at once, so a spin lock is held, interrupts off, for
   the few steps of each call and never while bytes are copied. */
#include <errno.h>
#include <stdbool.h>
#include <stdint.h>
#include <string.h>
#include "heap.h"

#ifdef RPSPINEL_HEAP_TEST /* test/host/c: on the host, one thread */
void rpspinel_heap_test_region(char **start, char **end);
#define HEAP_LOCK()             0
#define HEAP_UNLOCK(s)          (void)(s)
#define heap_region(start, end) rpspinel_heap_test_region(start, end)
#define heap_die(msg)           abort()
#include <stdlib.h>
/* only calls and definitions, not a struct's member of the name */
#define malloc(n)           heap_test_malloc(n)
#define calloc(n, size)     heap_test_calloc(n, size)
#define realloc(p, n)       heap_test_realloc(p, n)
#define free(p)             heap_test_free(p)
#define aligned_alloc(a, n) heap_test_aligned_alloc(a, n)
#define memalign(a, n)      heap_test_memalign(a, n)
#else
#include "pico.h"
#include "hardware/sync.h"
/* the linker script's: the RAM the firmware's data leaves */
extern char __heap_start[], __heap_end[];
static void heap_region(char **start, char **end) {
  *start = __heap_start;
  *end = __heap_end;
}
static spin_lock_t *heap_lock;
#define HEAP_LOCK()    spin_lock_blocking(heap_lock)
#define HEAP_UNLOCK(s) spin_unlock(heap_lock, s)
#define heap_die(msg)  panic(msg)
#endif

typedef struct block {
  size_t prev_size; /* the block before this one's size, when it is free */
  size_t head;      /* this one's size and the flags */
  struct block *next, *prev; /* on its list, when free */
} block;

#define USED        ((size_t)1) /* this block is in use */
#define PREV_USED   ((size_t)2) /* and the one before it */
#define FLAGS       ((size_t)7)
#define ALIGN       (2 * sizeof(size_t))
#define HEAD        (offsetof(block, next)) /* from the block to its bytes */
#define OVERHEAD    (sizeof(size_t))        /* a block's cost: its head */
#define MIN_BLOCK   (sizeof(block))
#define SL          16 /* lists a power of two is divided into */
#define SL_LOG2     4
#define FL          13 /* up to 512 KB on the RP2350 */
#define SMALL       (SL * ALIGN) /* below it, a list for each size */
#define MAX_REQUEST ((size_t)1 << 30)

static block *lists[FL][SL];
static uint32_t fl_map;
static uint32_t sl_map[FL];
static size_t heap_total, heap_used, heap_peak;
static bool ready;

static size_t size_of(const block *b) { return b->head & ~FLAGS; }
static block *after(block *b, size_t size) { return (block *)((char *)b + size); }
static void *bytes_of(block *b) { return (char *)b + HEAD; }
static block *block_of(void *p) { return (block *)((char *)p - HEAD); }
static int log2_of(size_t n) { return (int)(8 * sizeof(unsigned long)) - 1 - __builtin_clzl((unsigned long)n); }

static void list_of(size_t size, int *fl, int *sl) {
  if (size < SMALL) {
    *fl = 0;
    *sl = (int)(size / ALIGN);
    return;
  }
  int l = log2_of(size);
  *sl = (int)(size >> (l - SL_LOG2)) & (SL - 1);
  *fl = l - log2_of(SMALL) + 1;
  if (*fl >= FL) {
    *fl = FL - 1;
    *sl = SL - 1;
  }
}

static void list_add(block *b, size_t size) {
  int fl, sl;
  list_of(size, &fl, &sl);
  b->prev = NULL;
  b->next = lists[fl][sl];
  if (b->next) b->next->prev = b;
  lists[fl][sl] = b;
  fl_map |= 1u << fl;
  sl_map[fl] |= 1u << sl;
}

static void list_remove(block *b, size_t size) {
  int fl, sl;
  list_of(size, &fl, &sl);
  if (b->next) b->next->prev = b->prev;
  if (b->prev) {
    b->prev->next = b->next;
  } else if (!(lists[fl][sl] = b->next)) {
    if (!(sl_map[fl] &= ~(1u << sl))) fl_map &= ~(1u << fl);
  }
}

/* Makes the size bytes at b a free block; both neighbours are in use. */
static void make_free(block *b, size_t size) {
  b->head = size | PREV_USED;
  block *n = after(b, size);
  n->prev_size = size;
  n->head &= ~PREV_USED;
  list_add(b, size);
}

/* Gives back the size bytes at b, joined with a free block after them
   (the one before is in use). */
static void release(block *b, size_t size) {
  block *n = after(b, size);
  if (!(n->head & USED)) {
    size_t more = size_of(n);
    list_remove(n, more);
    size += more;
  }
  make_free(b, size);
}

/* A free block of at least size bytes, still on its list. The list
   searched is the first whose every block is large enough; the last one,
   for the largest, is walked. */
static block *find(size_t size) {
  int fl, sl;
  size_t want = size;
  if (want >= SMALL) want += ((size_t)1 << (log2_of(want) - SL_LOG2)) - 1;
  list_of(want, &fl, &sl);
  uint32_t m = sl_map[fl] & (~0u << sl);
  if (!m) {
    uint32_t f = fl + 1 < FL ? fl_map & (~0u << (fl + 1)) : 0;
    if (f) {
      fl = __builtin_ctz(f);
      m = sl_map[fl];
    }
  }
  if (m)
    for (block *b = lists[fl][__builtin_ctz(m)]; b; b = b->next)
      if (size_of(b) >= size) return b;
  /* the request's own list, whose blocks may be a little smaller */
  list_of(size, &fl, &sl);
  for (block *b = lists[fl][sl]; b; b = b->next)
    if (size_of(b) >= size) return b;
  return NULL;
}

static void setup(void) {
  char *start, *end;
  heap_region(&start, &end);
  /* the first block's bytes are aligned, so the block starts HEAD before */
  uintptr_t first = (((uintptr_t)start + HEAD + ALIGN - 1) & ~(uintptr_t)(ALIGN - 1)) - HEAD;
  uintptr_t last = (((uintptr_t)end - HEAD) & ~(uintptr_t)(ALIGN - 1)) - HEAD;
  size_t size = last - first;
  /* an in-use block of no size ends the heap */
  ((block *)last)->head = USED;
  make_free((block *)first, size);
  heap_total = size;
#ifndef RPSPINEL_HEAP_TEST
  heap_lock = spin_lock_init(spin_lock_claim_unused(true));
#endif
  ready = true;
}

static size_t block_size(size_t n) {
  size_t size = (n + OVERHEAD + ALIGN - 1) & ~(ALIGN - 1);
  return size < MIN_BLOCK ? MIN_BLOCK : size;
}

static void count(size_t taken, size_t given) {
  heap_used += taken;
  heap_used -= given;
  if (heap_used > heap_peak) heap_peak = heap_used;
}

/* Keeps size bytes of the in-use block b of have bytes and gives the rest
   back when it makes a block; answers what b has now. */
static size_t trim(block *b, size_t have, size_t size) {
  if (have - size < MIN_BLOCK) return have;
  b->head = size | (b->head & FLAGS);
  release(after(b, size), have - size);
  return size;
}

/* The first call comes while the runtime starts, on core 0 alone */
static void heap_ready(void) {
  if (!ready) setup();
}

void *rpspinel_heap_malloc(size_t n) {
  if (n > MAX_REQUEST) return NULL;
  heap_ready();
  size_t size = block_size(n);
  uint32_t save = HEAP_LOCK();
  block *b = find(size);
  if (b) {
    size_t have = size_of(b);
    list_remove(b, have);
    b->head |= USED;
    after(b, have)->head |= PREV_USED;
    count(trim(b, have, size), 0);
  }
  HEAP_UNLOCK(save);
  return b ? bytes_of(b) : NULL;
}

void rpspinel_heap_free(void *ptr) {
  if (!ptr) return;
  block *b = block_of(ptr);
  uint32_t save = HEAP_LOCK();
  size_t size = size_of(b);
  if (!(b->head & USED) || !(after(b, size)->head & PREV_USED)) {
    HEAP_UNLOCK(save);
    heap_die("free(): not a block in use (freed twice, or overwritten)");
    return;
  }
  count(0, size);
  if (!(b->head & PREV_USED)) {
    size_t before = b->prev_size;
    b = (block *)((char *)b - before);
    list_remove(b, before);
    size += before;
  }
  release(b, size);
  HEAP_UNLOCK(save);
}

/* Resizes in place when the block shrinks or the one after it is free and
   large enough; answers false otherwise. */
static bool resize(block *b, size_t size) {
  size_t have = size_of(b);
  size_t was = have;
  if (have < size) {
    block *n = after(b, have);
    if ((n->head & USED) || have + size_of(n) < size) return false;
    size_t more = size_of(n);
    list_remove(n, more);
    have += more;
    b->head = have | (b->head & FLAGS);
    after(b, have)->head |= PREV_USED;
  }
  count(trim(b, have, size), was);
  return true;
}

void *rpspinel_heap_realloc(void *ptr, size_t n) {
  if (!ptr) return rpspinel_heap_malloc(n);
  if (n > MAX_REQUEST) return NULL;
  block *b = block_of(ptr);
  uint32_t save = HEAP_LOCK();
  size_t had = size_of(b) - OVERHEAD;
  bool done = resize(b, block_size(n));
  HEAP_UNLOCK(save);
  if (done) return ptr;
  void *p = rpspinel_heap_malloc(n);
  if (!p) return NULL;
  memcpy(p, ptr, had < n ? had : n);
  rpspinel_heap_free(ptr);
  return p;
}

/* ---- the C library's names ---- */

void *malloc(size_t n) {
  void *p = rpspinel_heap_malloc(n);
  if (!p) errno = ENOMEM;
  return p;
}

void free(void *ptr) { rpspinel_heap_free(ptr); }

void *realloc(void *ptr, size_t n) {
  void *p = rpspinel_heap_realloc(ptr, n);
  if (!p) errno = ENOMEM;
  return p;
}

void *calloc(size_t count_, size_t size) {
  size_t n;
  if (__builtin_mul_overflow(count_, size, &n)) {
    errno = ENOMEM;
    return NULL;
  }
  void *p = malloc(n);
  if (p) memset(p, 0, n);
  return p;
}

/* A block align bytes too long, its start cut off where the aligned bytes
   begin and given back */
void *memalign(size_t align, size_t n) {
  if (align <= ALIGN) return malloc(n);
  if (n > MAX_REQUEST || align > MAX_REQUEST) {
    errno = ENOMEM;
    return NULL;
  }
  char *p = malloc(n + align + MIN_BLOCK);
  if (!p) return NULL;
  uint32_t save = HEAP_LOCK();
  block *b = block_of(p);
  size_t have = size_of(b);
  if ((uintptr_t)p % align != 0) {
    char *q = (char *)(((uintptr_t)p + MIN_BLOCK + align - 1) & ~(uintptr_t)(align - 1));
    size_t cut = (size_t)(q - p);
    block *a = block_of(q);
    a->head = (have - cut) | USED;
    count(0, cut);
    if (!(b->head & PREV_USED)) {
      size_t before = b->prev_size;
      b = (block *)((char *)b - before);
      list_remove(b, before);
      cut += before;
    }
    make_free(b, cut);
    b = a;
    have = size_of(a);
  }
  count(trim(b, have, block_size(n)), have);
  HEAP_UNLOCK(save);
  return bytes_of(b);
}

void *aligned_alloc(size_t align, size_t n) { return memalign(align, n); }

#ifndef RPSPINEL_HEAP_TEST
/* FreeRTOS's */
void *pvPortMalloc(size_t n) { return rpspinel_heap_malloc(n); }
void vPortFree(void *ptr) { rpspinel_heap_free(ptr); }
#endif

/* ---- figures ---- */

size_t rpspinel_heap_free_size(void) {
  heap_ready();
  return heap_total - heap_used;
}

void rpspinel_heap_get_info(rpspinel_heap_info *info) {
  heap_ready();
  uint32_t save = HEAP_LOCK();
  size_t largest = 0;
  if (fl_map) {
    int fl = 31 - __builtin_clz(fl_map);
    for (block *b = lists[fl][31 - __builtin_clz(sl_map[fl])]; b; b = b->next)
      if (size_of(b) > largest) largest = size_of(b);
  }
  info->total = heap_total;
  info->used = heap_used;
  info->free = heap_total - heap_used;
  info->minimum_free = heap_total - heap_peak;
  info->largest = largest > OVERHEAD ? largest - OVERHEAD : 0;
  HEAP_UNLOCK(save);
}
