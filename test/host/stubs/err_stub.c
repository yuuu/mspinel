/* rpspinel_err_name for the host: the names of the codes the stubs answer. */
#include "stub.h"

const char *rpspinel_err_name(int err) {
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
