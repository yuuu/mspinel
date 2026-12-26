/* The codes the packages' C answers: 0 for success, and otherwise the
   SDK's own (esp_err_t, pico/error.h), which Ruby tells apart only by name
   or by the text the C side gives. A code that Ruby acts on is a constant
   of the package's header instead. */
#ifndef MSPINEL_ERR_H
#define MSPINEL_ERR_H

/* an SDK code's name, "PICO_ERROR_TIMEOUT" and the like, for a message
   (each port's) */
const char *mspinel_err_name(int err);

/* Keeps why a call failed, for the calling program alone (core/vm/err.c),
   and answers code. For a failure a name does not explain: what this chip
   has run out of, which pin is in the way. */
int mspinel_fail(int code, const char *format, ...) __attribute__((format(printf, 2, 3)));

/* the last text the calling program was given so, "" when none was */
const char *mspinel_reason(void);

#endif
