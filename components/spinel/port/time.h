/* picolibc's clocks (declared for this port by _POSIX_TIMERS,
   CMakeLists.txt; defined in sp_pico.c), and Process.clock_gettime of
   either CPU clock reading the monotonic one, as Spinel's wasm32-wasi port
   does (lib/wasi/time.h): what other tasks ran in between is counted in. */
#ifndef RPSPINEL_TIME_H
#define RPSPINEL_TIME_H
#include_next <time.h>
#undef CLOCK_PROCESS_CPUTIME_ID
#define CLOCK_PROCESS_CPUTIME_ID CLOCK_MONOTONIC
#undef CLOCK_THREAD_CPUTIME_ID
#define CLOCK_THREAD_CPUTIME_ID CLOCK_MONOTONIC
#endif
