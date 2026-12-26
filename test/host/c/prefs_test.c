/* packages/preferences/ports/pico-sdk/prefs_log.c on the host, over an array that behaves
   as NOR flash does (programming only clears bits), first against a table
   of what was written, then with the power cut in the middle of each erase
   and page program of a write. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../../../packages/preferences/ports/pico-sdk/prefs_log.c"

static uint8_t flash[PREFS_SIZE];
static int budget = -1; /* flash operations until the power goes, or -1 */
static int erases, programs;

static int cut(void) { return budget >= 0 && budget-- == 0; }
static int dead(void) { return budget == -2; }

int prefs_flash_erase(uint32_t offset, uint32_t size) {
  for (uint32_t done = 0; done < size; done += PREFS_SECTOR) {
    if (dead()) return PREFS_FAILED;
    erases++;
    if (cut()) { /* half erased: any bits */
      for (uint32_t i = 0; i < PREFS_SECTOR; i++) flash[offset + done + i] |= (uint8_t)rand();
      budget = -2;
      return PREFS_FAILED;
    }
    memset(flash + offset + done, 0xff, PREFS_SECTOR);
  }
  return 0;
}

int prefs_flash_program(uint32_t offset, const uint8_t page[PREFS_PAGE]) {
  if (dead()) return PREFS_FAILED;
  programs++;
  int half = cut();
  for (uint32_t i = 0; i < PREFS_PAGE; i++) flash[offset + i] &= half ? page[i] | (uint8_t)rand() : page[i];
  if (half) budget = -2;
  return half ? PREFS_FAILED : 0;
}

const uint8_t *prefs_flash(void) { return flash; }

#define KEYS 24
static char want[KEYS][PREFS_VALUE_MAX + 1];
static int has[KEYS];

static void name(int k, char *ns, char *key) {
  sprintf(ns, k % 3 ? "ns%d" : "a_namespace_15c", k % 3);
  sprintf(key, k % 5 ? "key%d" : "a_long_key_%d", k);
}

static int fail(const char *what) {
  printf("FAIL prefs: %s\n", what);
  return 1;
}

/* every key but except holds what it should */
static int all_right(int except) {
  char ns[32], key[32], got[PREFS_VALUE_MAX + 1];
  for (int k = 0; k < KEYS; k++) {
    if (k == except) continue;
    name(k, ns, key);
    int rc = prefs_get(ns, key, got);
    if (rc != (has[k] ? PREFS_OK : PREFS_NOT_FOUND) || (has[k] && strcmp(got, want[k]) != 0)) return 0;
  }
  return 1;
}

static void random_value(char *v) {
  int n = rand() % 10 ? rand() % 60 : rand() % 900;
  for (int i = 0; i < n; i++) v[i] = (char)('a' + rand() % 26);
  v[n] = '\0';
}

int main(void) {
  char ns[32], key[32], v[PREFS_VALUE_MAX + 2], got[PREFS_VALUE_MAX + 1];
  srand(1);
  memset(flash, 0xff, sizeof flash);
  if (prefs_get("a", "b", got) != PREFS_NOT_FOUND || prefs_set("a", "b", NULL) != PREFS_OK || programs)
    return fail("a blank flash");

  for (int i = 0; i < 4000; i++) {
    int k = rand() % KEYS, del = rand() % 6 == 0;
    name(k, ns, key);
    random_value(v);
    if (prefs_set(ns, key, del ? NULL : v) != PREFS_OK) return fail("a write failed");
    has[k] = !del;
    strcpy(want[k], v);
    if (i % 10 == 0 && !all_right(-1)) return fail("a value is wrong");
  }
  if (!all_right(-1)) return fail("a value is wrong at the end");
  int spent = erases;

  int before = programs;
  for (int k = 0; k < KEYS; k++) {
    name(k, ns, key);
    if (prefs_set(ns, key, has[k] ? want[k] : NULL) != PREFS_OK) return fail("writing the same again");
  }
  if (programs != before) return fail("writing the same again wears the flash");

  /* the power goes at a random flash operation of a write */
  int cuts = 0;
  for (int i = 0; i < 4000; i++) {
    int k = rand() % KEYS, del = rand() % 6 == 0;
    name(k, ns, key);
    random_value(v);
    budget = rand() % (rand() % 4 ? 6 : 60);
    int rc = prefs_set(ns, key, del ? NULL : v);
    int went = budget == -2;
    budget = -1;
    cuts += went;
    if (!went && rc != PREFS_OK) return fail("a write failed after a cut");
    if (!all_right(k)) return fail("a cut lost another key");
    int found = prefs_get(ns, key, got) == PREFS_OK;
    int is_new = del ? !found : found && strcmp(got, v) == 0;
    int is_old = found == has[k] && (!found || strcmp(got, want[k]) == 0);
    if (!(is_new || (went && is_old))) return fail("a cut left neither the old value nor the new");
    has[k] = found;
    strcpy(want[k], found ? got : "");
  }

  /* more than fits */
  memset(v, 'x', PREFS_VALUE_MAX);
  v[PREFS_VALUE_MAX] = '\0';
  int rc = PREFS_OK, n = 0;
  for (; n < 40 && rc == PREFS_OK; n++) {
    sprintf(key, "big%d", n);
    rc = prefs_set("big", key, v);
  }
  if (rc != PREFS_FULL || n < 10) return fail("a full log");
  if (!all_right(-1)) return fail("a full log lost a key");
  for (int i = 0; i < n - 1; i++) {
    sprintf(key, "big%d", i);
    if (prefs_get("big", key, got) != PREFS_OK || strcmp(got, v) != 0) return fail("a full log lost a big value");
  }
  if (prefs_set("big", "big0", NULL) != PREFS_OK || prefs_set("small", "k", "v") != PREFS_OK)
    return fail("no room after a deletion");
  printf("ok prefs: 4000 writes with %d sector erases, %d power cuts\n", spent, cuts);
  return 0;
}
