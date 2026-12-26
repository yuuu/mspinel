/* As much of mspinel_os.h and mspinel_vm.h as the packages' common C asks
   for: one program, on one thread. */
#include <stdlib.h>
#include <time.h>
#include "mspinel_os.h"
#include "mspinel_vm.h"

void mspinel_os_lock(void) {}
void mspinel_os_unlock(void) {}

void mspinel_os_sleep_ms(int ms) {
  struct timespec ts = { .tv_sec = ms / 1000, .tv_nsec = ms % 1000 * 1000000L };
  nanosleep(&ts, NULL);
}

void *mspinel_vm_local(const void *key, size_t size, void (*fini)(void *block)) {
  static struct {
    const void *key;
    void *block;
  } blocks[8];
  (void)fini;
  for (int i = 0; i < 8; i++) {
    if (blocks[i].key == key) return blocks[i].block;
    if (blocks[i].key) continue;
    blocks[i].key = key;
    return blocks[i].block = calloc(1, size);
  }
  return NULL;
}
