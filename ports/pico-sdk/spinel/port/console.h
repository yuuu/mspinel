/* The console (console.c): the SDK's stdio, USB CDC and UART0, a line at a
   time for each task. */
#ifndef MSPINEL_CONSOLE_H
#define MSPINEL_CONSOLE_H
#include <stddef.h>

void mspinel_console_write(const char *s, size_t n);
/* up to n bytes, waiting for the first; other tasks run meanwhile */
size_t mspinel_console_read(char *s, size_t n);
/* bytes one read would answer at once (0 or 1) */
int mspinel_console_readable(void);
void mspinel_console_flush(void);
/* flushes and frees the calling task's line, before the task goes */
void mspinel_console_end(void);

#endif
