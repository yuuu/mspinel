/* Strings under a namespace and a key, kept in flash as a log (prefs_log.c).
   The flash itself is the caller's, so test/host/c/prefs_test.c can run it
   on an array and cut the power at any point. */
#ifndef RPSPINEL_PREFS_LOG_H
#define RPSPINEL_PREFS_LOG_H
#include <stddef.h>
#include <stdint.h>

#define PREFS_SECTOR    4096
#define PREFS_PAGE      256
#define PREFS_BANK      (4 * PREFS_SECTOR)
#define PREFS_SIZE      (2 * PREFS_BANK)
#define PREFS_NAME_MAX  15
#define PREFS_VALUE_MAX 1023

enum { PREFS_OK = 0, PREFS_NOT_FOUND = -1, PREFS_FULL = -2, PREFS_FAILED = -3 };

/* The PREFS_SIZE bytes of flash the log has, as offsets from their start.
   Both answer 0, or PREFS_FAILED. */
int prefs_flash_erase(uint32_t offset, uint32_t size);                   /* whole sectors, to 0xff */
int prefs_flash_program(uint32_t offset, const uint8_t page[PREFS_PAGE]); /* one page; 1 bits stay as they are */
const uint8_t *prefs_flash(void);                                        /* to read them */

/* The value of key in ns into value (PREFS_VALUE_MAX + 1 bytes, with its
   NUL): PREFS_OK or PREFS_NOT_FOUND */
int prefs_get(const char *ns, const char *key, char *value);
/* Writes it, or with value NULL deletes it. A cut of the power at any
   point leaves the old value or the new one, and every other as it was. */
int prefs_set(const char *ns, const char *key, const char *value);

#endif
