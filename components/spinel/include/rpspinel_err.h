/* The codes the packages' C answers: the Pico SDK's (pico/error.h), 0 or
   negative. */
#ifndef RPSPINEL_ERR_H
#define RPSPINEL_ERR_H
#include "pico/error.h"

/* a code's name, "PICO_ERROR_TIMEOUT" and the like, for a message */
const char *rpspinel_err_name(int err);

#endif
