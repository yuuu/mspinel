#include "pico.h"
#include "rpspinel_err.h"

const char *rpspinel_err_name(int err) {
#define NAME(code) \
  case code: return #code
  switch (err) {
    NAME(PICO_OK);
    NAME(PICO_ERROR_GENERIC);
    NAME(PICO_ERROR_TIMEOUT);
    NAME(PICO_ERROR_NO_DATA);
    NAME(PICO_ERROR_NOT_PERMITTED);
    NAME(PICO_ERROR_INVALID_ARG);
    NAME(PICO_ERROR_IO);
    NAME(PICO_ERROR_BADAUTH);
    NAME(PICO_ERROR_CONNECT_FAILED);
    NAME(PICO_ERROR_INSUFFICIENT_RESOURCES);
    NAME(PICO_ERROR_INVALID_STATE);
    NAME(PICO_ERROR_INVALID_DATA);
    NAME(PICO_ERROR_NOT_FOUND);
    NAME(PICO_ERROR_VERSION_MISMATCH);
    NAME(PICO_ERROR_RESOURCE_IN_USE);
  default: return "unknown error";
  }
#undef NAME
}
