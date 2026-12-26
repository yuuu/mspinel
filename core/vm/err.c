/* The text of a program's last failure (mspinel_err.h) */
#include <stdarg.h>
#include <stdio.h>
#include "mspinel_err.h"
#include "mspinel_vm.h"

#define REASON_MAX 256

static char *reason(void) {
  static const char key;
  return mspinel_vm_local(&key, REASON_MAX, NULL);
}

int mspinel_fail(int code, const char *format, ...) {
  char *r = reason();
  if (r) {
    va_list args;
    va_start(args, format);
    vsnprintf(r, REASON_MAX, format, args);
    va_end(args);
  }
  return code;
}

const char *mspinel_reason(void) {
  const char *r = reason();
  return r ? r : "";
}
