/* The console under stdin, stdout and stderr, which picolibc_interface.c
   of the SDK makes one stream of single characters over stdio_putchar,
   stdio_getchar and stdio_flush. The link gives it these in their place
   (--wrap):

   - out: each task gathers its line and hands it to the SDK whole, so the
     lines of two programs never mix, and a character does not cost a pass
     over the drivers. A line goes out at its "\n", at LINE_MAX bytes, on
     fflush, and before the task reads the console.
   - in: the SDK's stdio_getchar spins until a character comes; this one
     sleeps between looks. A CR, or a CR LF, from a terminal reads as "\n". */
#include <stdbool.h>
#include "pico/stdio.h"
#include "FreeRTOS.h"
#include "task.h"
#include "console.h"
#include "heap.h"

#define LINE_MAX 160

typedef struct {
  int len;
  char text[LINE_MAX];
} line;

static __thread line *out;

static void push(void) {
  if (!out || out->len == 0) return;
  int len = out->len;
  out->len = 0;
  stdio_put_string(out->text, len, false, true);
}

void rpspinel_console_write(const char *s, size_t n) {
  if (!out && (out = rpspinel_heap_malloc(sizeof *out))) out->len = 0;
  if (!out) {
    stdio_put_string(s, (int)n, false, true); /* no room for a line: as it comes */
    return;
  }
  for (size_t i = 0; i < n; i++) {
    out->text[out->len++] = s[i];
    if (s[i] == '\n' || out->len == LINE_MAX) push();
  }
}

void __real_stdio_flush(void); /* the SDK's */

void rpspinel_console_flush(void) {
  push();
  __real_stdio_flush();
}

void rpspinel_console_end(void) {
  rpspinel_console_flush();
  rpspinel_heap_free(out);
  out = NULL;
}

/* a character looked at (rpspinel_console_readable) and not read yet, or
   -1; one console, so one for every task */
static int ahead = -1;
static bool after_cr;

static int next_char(void) {
  int c = ahead;
  if (c >= 0) {
    ahead = -1;
    return c;
  }
  c = stdio_getchar_timeout_us(0);
  if (c == '\n' && after_cr) {
    after_cr = false;
    c = stdio_getchar_timeout_us(0);
  }
  if (c < 0) return -1;
  after_cr = c == '\r';
  return after_cr ? '\n' : c;
}

int rpspinel_console_readable(void) {
  if (ahead < 0) ahead = next_char();
  return ahead >= 0;
}

size_t rpspinel_console_read(char *s, size_t n) {
  if (n == 0) return 0;
  rpspinel_console_flush();
  int c;
  while ((c = next_char()) < 0) vTaskDelay(pdMS_TO_TICKS(5));
  size_t got = 0;
  do { s[got++] = (char)c; } while (c != '\n' && got < n && (c = next_char()) >= 0);
  return got;
}

/* picolibc_interface.c's calls */
int __wrap_stdio_putchar(int c) {
  char ch = (char)c;
  rpspinel_console_write(&ch, 1);
  return c;
}

int __wrap_stdio_getchar(void) {
  char c;
  rpspinel_console_read(&c, 1);
  return (unsigned char)c;
}

void __wrap_stdio_flush(void) { rpspinel_console_flush(); }
