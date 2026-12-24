# CLAUDE.md

Runs Ruby compiled by Spinel, a Ruby AOT compiler, on the RP2350 (Raspberry
Pi Pico 2 and Pico 2 W), on the Pico SDK 2.3.1 and FreeRTOS SMP. The sister
of espinel (`../espinel`, the ESP32); a fix to code the two share usually
belongs in both. Usage is in README.md.

## Rules

- Write everything in this repository in English: code, comments, commit
  messages, docs.
- Do not modify the Spinel checkout (`../spinel`, `/opt/spinel` in the
  container). Supply what is missing from `components/spinel/port/`, and
  look in Spinel's `lib/newlib/` first.
- Build and run only through the Rake tasks (`bundle exec rake -T`), which
  run in the Docker image; `rake flash` and `rake monitor` run on the host.
- Run `rake format` before committing. RuboCop has Layout and Lint only:
  Style rewrites can produce Ruby Spinel rejects.
- Say in README's Status what has been run on a board, and only that.

## Layout

- `Rakefile`: host-side tasks. `build/<board>/` per `BOARD`;
  `build/<board>-sim/` is the same without the USB console, for `rake sim`.
  Every build passes `RPSPINEL_MAIN` and `RPSPINEL_DEPS`, so a cached value
  never outlives the call. `tools/spin_toml.rb` reads a project's path
  dependencies, `tools/pico.rb` is flash and monitor.
- `docker/Dockerfile`: the toolchain, SDK, FreeRTOS, picotool, rp2350sim and
  Spinel, each pinned.
- `CMakeLists.txt`: the options (`RPSPINEL_STACK_CHECK`,
  `RPSPINEL_USB_CONSOLE`, `RPSPINEL_TEST_MARKERS`, `RPSPINEL_HOSTNAME`).
- `main/`: compiles every program (the entry point and each `tasks/*.rb`)
  to C and links each into a VM, one relocatable object with its own copy of
  Spinel's runtime and every symbol local but `rpspinel_vm_<name>_run`.
  `main.c` starts the console and the main VM.
- `components/spinel/`: the runtime and the VMs.
  - `vms.c`: the table of VMs and their FreeRTOS tasks. `vm/vm.c`: linked
    into each VM (exit handlers, `malloc` under pressure, the GC's budget,
    the stack check).
  - `port/`: linked once. `heap.c` the firmware's one heap (`malloc` and
    `pvPortMalloc`); `console.c` stdin and stdout, a line buffer per task;
    `locks.c` picolibc's locks; `sp_pico.c` the POSIX calls; `sockets.c`
    lwIP under the socket calls; `radio.c` the CYW43 driver's start;
    `err.c` the names of the SDK's error codes.
  - `config/`: `FreeRTOSConfig.h`, `lwipopts.h`.
- `packages/<name>/`: `require "<name>"`. Their C is linked once and called
  by every VM, so it names none of Spinel's globals, and what it keeps for
  one program goes through `rpspinel_vm_local`. Two programs may call it at
  once.
- `test/host/`, `test/host/c/`, `test/sim/`: see README's Tests. The stubs
  answer the SDK's codes (`stubs/stub.h`).

## Things to know

- Pico SDK libraries are INTERFACE: their sources compile into whatever
  links them. Archives and VM objects therefore link `spinel_headers` only,
  and the executable alone links `spinel`.
- File descriptors: 0 to 2 the console, 3 `/dev/null` (Spinel puts it under
  a closed IO), 4 on lwIP's (`LWIP_SOCKET_OFFSET`). The sockets register
  themselves on first use, so a program without any links no lwIP.
- `lwipopts.h` includes `<fcntl.h>`: lwIP otherwise defines an `O_NONBLOCK`
  of its own and refuses the C library's.
- picolibc's lock functions are empty stubs unless replaced (`locks.c`).
- `--specs=picolibc.specs` puts picolibc's `<picotls.h>` before the SDK's,
  so `PICO_THREAD_LOCAL_SUPPORT_THREAD_POINTER` is set by hand. The SDK's
  `__aeabi_read_tp` can answer the other core's pointer when a task moves
  between its two reads; `sp_pico.c` wraps it with interrupts off.
- The executable is linked as C: libstdc++'s maths clash with picolibc's.
- `configSUPPORT_STATIC_ALLOCATION` is on for `locks.c`. With it the SDK's
  `async_context_freertos` wants its stack from the caller (`sockets.c`).
- lwIP and the CYW43 driver share one async_context (`port/net.h`).
  `cyw43_driver_init` does not touch the chip; `radio.c` asks it for
  something so that a dead chip is an error at once.
- A flash write goes through `flash_safe_execute`, which stops the other
  core. `Preferences` has two 16 KB banks that end one sector before the
  flash does (the last sector is left for the RP2350-E10 workaround).
- Erratum E9: `gpio.c` turns the input buffer on only for the moment of a
  read on a pulled-down input.
- Integers are 32-bit, `mmap` fails, Thread and Fiber are not supported, and
  `GC.start` does not reclaim objects made by top-level code: all as in
  espinel.
- rp2350sim runs about 12 million cycles a second of the 150: a second of
  `sleep` on the chip can take 12 of the wall's. Keep the waits in
  `test/sim` short. It prints what every UART sends. Its W25Q16 answers the
  JEDEC id one byte early. It does not model the SDK's PIO transport to the
  Wi-Fi chip, nor E9.
- A panic prints `*** PANIC ***`; name its addresses with `rake addr2line`.
