/* mspinel_preferences.h: what is the same wherever the values are kept */
#include <string.h>
#include "mspinel_err.h"
#include "mspinel_preferences.h"
#include "mspinel_vm.h"

/* The value each program looked up last: two VMs may read at once, so it
   cannot be a static. */
static char *value_buffer(void) {
  static const char key;
  return mspinel_vm_local(&key, MSPINEL_PREFS_VALUE_MAX + 1, NULL);
}

int mspinel_prefs_get(const char *ns, const char *key) {
  char *value = value_buffer();
  if (!value) return mspinel_fail(-1, "out of memory");
  int err = mspinel_prefs_read(ns, key, value);
  if (err != 0) value[0] = '\0';
  return err;
}

const char *mspinel_prefs_value(void) {
  const char *value = value_buffer();
  return value ? value : "";
}

int mspinel_prefs_set(const char *ns, const char *key, const char *value) {
  size_t len = strlen(value);
  if (len > MSPINEL_PREFS_VALUE_MAX)
    return mspinel_fail(-1, "the value is %u bytes long (%d at most)", (unsigned)len, MSPINEL_PREFS_VALUE_MAX);
  return mspinel_prefs_write(ns, key, value);
}

int mspinel_prefs_delete(const char *ns, const char *key) { return mspinel_prefs_write(ns, key, NULL); }
