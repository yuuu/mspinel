/* mspinel_err.h for the host: the names of the codes the stubs answer, and
   the text of the last failure. */
#include <stdarg.h>
#include <stdio.h>
#include "mspinel_err.h"
#include "stub.h"

static char reason[96];

int mspinel_fail(int code, const char *format, ...) {
  va_list args;
  va_start(args, format);
  vsnprintf(reason, sizeof reason, format, args);
  va_end(args);
  return code;
}

const char *mspinel_reason(void) { return reason; }

const char *mspinel_err_name(int err) {
  switch (err) {
  case PICO_OK: return "PICO_OK";
  case PICO_ERROR_GENERIC: return "PICO_ERROR_GENERIC";
  case PICO_ERROR_TIMEOUT: return "PICO_ERROR_TIMEOUT";
  case PICO_ERROR_INVALID_ARG: return "PICO_ERROR_INVALID_ARG";
  case PICO_ERROR_INSUFFICIENT_RESOURCES: return "PICO_ERROR_INSUFFICIENT_RESOURCES";
  case PICO_ERROR_INVALID_STATE: return "PICO_ERROR_INVALID_STATE";
  case PICO_ERROR_NOT_FOUND: return "PICO_ERROR_NOT_FOUND";
  case PICO_ERROR_RESOURCE_IN_USE: return "PICO_ERROR_RESOURCE_IN_USE";
  default: return "unknown error";
  }
}
