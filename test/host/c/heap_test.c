/* ports/pico-sdk/spinel/port/heap.c on the host: random malloc, realloc,
   memalign and free against what each block should hold, and the whole
   heap back in one block when everything is freed. */
#define MSPINEL_HEAP_TEST 1
#include "../../../ports/pico-sdk/spinel/port/heap.c"
#undef malloc
#undef free
#undef realloc
#undef calloc
#include <stdio.h>

static _Alignas(16) char region[400 * 1024];
void mspinel_heap_test_region(char **start, char **end) {
  *start = region + 4;
  *end = region + sizeof region - 12;
}

#define SLOTS 3000
static struct {
  unsigned char *p;
  size_t n;
  unsigned char fill;
} slots[SLOTS];

static int fail(const char *what) {
  printf("FAIL heap: %s\n", what);
  return 1;
}

static int intact(int i, size_t n) {
  for (size_t k = 0; k < n; k++)
    if (slots[i].p[k] != slots[i].fill) return 0;
  return 1;
}

static unsigned long long seed = 1;
static unsigned rnd(void) {
  seed = seed * 6364136223846793005ull + 1442695040888963407ull;
  return (unsigned)(seed >> 33);
}

/* every block in turn, by address: sizes, flags and no two free side by side */
static int consistent(void) {
  char *start, *end;
  mspinel_heap_test_region(&start, &end);
  block *b = (block *)((((uintptr_t)start + HEAD + ALIGN - 1) & ~(uintptr_t)(ALIGN - 1)) - HEAD);
  size_t used = 0, total = 0;
  int prev_used = 1;
  size_t prev = 0;
  while (size_of(b)) {
    size_t size = size_of(b);
    if (!!(b->head & PREV_USED) != prev_used) return 0;
    if (!prev_used && (b->prev_size != prev || !(b->head & USED))) return 0;
    prev_used = !!(b->head & USED);
    prev = size;
    total += size;
    if (prev_used) used += size;
    b = after(b, size);
  }
  return total == heap_total && used == heap_used;
}

int main(void) {
  mspinel_heap_info at_start, info;
  mspinel_heap_get_info(&at_start);
  int refused = 0;
  for (int step = 0; step < 2000000; step++) {
    int i = (int)(rnd() % SLOTS);
    size_t n = rnd() % 8 ? rnd() % 200 : rnd() % 9000;
    if (!slots[i].p) {
      size_t align = 0;
      if (rnd() % 16 == 0) align = (size_t)16 << (rnd() % 6);
      slots[i].p = align ? heap_test_memalign(align, n) : heap_test_malloc(n);
      if (!slots[i].p) {
        refused++;
        continue;
      }
      if ((uintptr_t)slots[i].p % (align ? align : ALIGN)) return fail("a misaligned block");
    } else if (!intact(i, slots[i].n)) {
      return fail("a block was overwritten");
    } else if (rnd() % 3 == 0) {
      unsigned char *p = heap_test_realloc(slots[i].p, n);
      if (!p) {
        refused++;
        continue;
      }
      slots[i].p = p;
      if (!intact(i, n < slots[i].n ? n : slots[i].n)) return fail("realloc lost bytes");
    } else {
      heap_test_free(slots[i].p);
      slots[i].p = NULL;
      continue;
    }
    slots[i].n = n;
    slots[i].fill = (unsigned char)rnd();
    memset(slots[i].p, slots[i].fill, n);
    if (step % 20011 == 0 && !consistent()) return fail("the blocks do not add up");
  }
  if (!refused) return fail("the heap never filled up: the test is too small");
  for (int i = 0; i < SLOTS; i++) heap_test_free(slots[i].p);
  if (!consistent()) return fail("the blocks do not add up at the end");
  mspinel_heap_get_info(&info);
  if (info.used != 0 || info.largest != at_start.largest) return fail("the heap did not come back whole");
  /* the largest malloc promised is the largest there is */
  void *p = heap_test_malloc(info.largest);
  if (!p || heap_test_malloc(1)) return fail("the largest block is not what it said");
  heap_test_free(p);
  if (heap_test_malloc((size_t)-1) || heap_test_calloc((size_t)-1, 2)) return fail("an impossible size was granted");
  printf("ok heap: 2000000 steps, %d refused\n", refused);
  return 0;
}
