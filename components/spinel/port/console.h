/* The console (console.c): the SDK's stdio, USB CDC and UART0, a line at a
   time for each task. */
#ifndef RPSPINEL_CONSOLE_H
#define RPSPINEL_CONSOLE_H
#include <stddef.h>

void rpspinel_console_write(const char *s, size_t n);
/* up to n bytes, waiting for the first; other tasks run meanwhile */
size_t rpspinel_console_read(char *s, size_t n);
/* bytes one read would answer at once (0 or 1) */
int rpspinel_console_readable(void);
void rpspinel_console_flush(void);
/* flushes and frees the calling task's line, before the task goes */
void rpspinel_console_end(void);

#endif
