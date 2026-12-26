/* The contract of the preferences package. preferences.rb binds the first
   part, which preferences.c has for every port; each port
   (ports/<sdk>/preferences.c) implements the second, where the values are
   kept. A call that fails leaves its reason, for a message, in
   mspinel_reason() (mspinel_err.h). */
#ifndef MSPINEL_PREFERENCES_H
#define MSPINEL_PREFERENCES_H

/* the longest name of a namespace or a key, and the longest value, in
   bytes without the NUL */
#define MSPINEL_PREFS_NAME_MAX  15
#define MSPINEL_PREFS_VALUE_MAX 1023
/* there is no such key (not an error, nor any SDK's code) */
#define MSPINEL_PREFS_NOT_FOUND 1

/* ---- what Ruby calls ---- */

/* Looks key up in namespace ns: 0, MSPINEL_PREFS_NOT_FOUND or an error.
   mspinel_prefs_value is what the calling program's last one found. */
int mspinel_prefs_get(const char *ns, const char *key);
const char *mspinel_prefs_value(void);

int mspinel_prefs_set(const char *ns, const char *key, const char *value);

/* 0 also when there was no such key */
int mspinel_prefs_delete(const char *ns, const char *key);

/* ---- what a port implements ---- */

/* Gets the storage ready, before the other calls. Every program calls it,
   and may do so again. */
int mspinel_prefs_init(void);

/* The value of key into value, MSPINEL_PREFS_VALUE_MAX + 1 bytes: 0,
   MSPINEL_PREFS_NOT_FOUND or an error. */
int mspinel_prefs_read(const char *ns, const char *key, char *value);

/* Keeps value, within the limits above, or with NULL removes the key. It is
   in the flash when this returns, and a power cut meanwhile leaves the old
   value or the new. */
int mspinel_prefs_write(const char *ns, const char *key, const char *value);

#endif
