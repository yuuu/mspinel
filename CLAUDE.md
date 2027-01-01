# CLAUDE.md

Runs Ruby compiled by Spinel, a Ruby AOT compiler, on microcontrollers: the
RP2350 (Raspberry Pi Pico 2 and Pico 2 W) on the Pico SDK 2.3.1 and FreeRTOS
SMP, and the ESP32-S3 on ESP-IDF v6.1. It started from espinel
(`../espinel`, for the ESP32 alone), a separate repository; a fix to code
the two share usually belongs in both. Usage is in README.md.

## Rules

- Write everything in this repository in English: code, comments, commit
  messages, docs.
- Do not modify the Spinel checkout (`../spinel`, `/opt/spinel` in the
  container). Supply what is missing from `ports/<sdk>/`, and look in Spinel's `lib/newlib/` first.
- Build and run only through the Rake tasks (`bundle exec rake -T`), which
  run in the Docker image; `rake flash` and `rake monitor` run on the host.
- Run `rake format` before committing. RuboCop has Layout and Lint only:
  Style rewrites can produce Ruby Spinel rejects.
- Say in README's Status what has been run on a board, and only that.

## Layout

- `Rakefile`: host-side tasks. `build/<board>/` per `BOARD`;
  `build/<board>-sim/` is the same without the USB console, for `rake sim`.
  Every build passes `MSPINEL_MAIN` and `MSPINEL_DEPS`, so a cached value
  never outlives the call. A task that depends on the SDK
  asks `BOARD.esp?` and runs in `board_container`.
- `cli/`: the `mspinel` gem, the command that builds a project in a release
  image. `lib/mspinel/` is shared with the Rakefile but for `cli.rb`:
  `spin_toml.rb` reads a project's path dependencies, `board.rb` lists the
  boards (the gem has no `boards/`; a test compares them) and names their
  images, `pico.rb` and `esp.rb` are flash and monitor. It runs on Ruby 3.2.
  A build option added to the Rakefile usually belongs in `cli.rb` too.
  `test/` (`rake test:cli`) puts a fake `docker` on PATH.
- `docker/release.Dockerfile`: the release images, a target for each SDK on
  its development image, with mspinel at `/opt/mspinel` (`rake
  release:image`). `release.Dockerfile.dockerignore` lists what goes in. The
  user running a build cannot write there: what a build makes goes in the
  project's `build/<board>/`, which `cli.rb` starts anew for another image.
- `boards/<name>/`: see its README. A pin or an LED's place goes in
  `board.rb`, never in a package or an example.
- `core/`: what no SDK is named in, prefixed `mspinel_`.
  - `include/mspinel_os.h`: what core asks of the RTOS and the C library
    (threads, a lock, semaphores, queues, the heap). Each port implements
    it (`port/os.c`). `mspinel_vm.h`: the table of VMs. `mspinel_err.h`:
    error names, and `mspinel_fail`, which keeps a failure's text for the
    calling program.
  - `vm/vms.c`: the table of VMs and their threads. `vm/vm.c`: linked into
    each VM (exit handlers, `malloc` under pressure, the GC's budget, the
    stack check). `vm/err.c`.
  - `cmake/`: `runtime.cmake` (Spinel's sources), `programs.cmake` (the
    programs, the table of VMs, the packages' C for `MSPINEL_PORT`),
    `vms.cmake` (compiles each program to C and links it into a VM, one
    relocatable object with its own copy of the runtime and every symbol
    local but `mspinel_vm_<name>_run`), `check_ports.cmake` (stops the
    build on a package without C for the port).
- `ports/<sdk>/`: a project as that SDK wants one, which includes
  `core/cmake/`.
- `ports/pico-sdk/`: the RP2350. `CMakeLists.txt` has the options
  (`MSPINEL_STACK_CHECK`, `MSPINEL_USB_CONSOLE`, `MSPINEL_TEST_MARKERS`,
  `MSPINEL_HOSTNAME`), `docker/Dockerfile` the toolchain, SDK, FreeRTOS,
  picotool, rp2350sim and Spinel, each pinned, and `main/main.c` starts the
  console and the main VM. `spinel/`:
  - `port/`: linked once. `os.c` is `mspinel_os.h`; `heap.c` the firmware's
    one heap (`malloc` and `pvPortMalloc`); `console.c` stdin and stdout, a
    line buffer per task; `locks.c` picolibc's locks; `sp_pico.c` the POSIX
    calls; `sockets.c` lwIP under the socket calls; `radio.c` the CYW43
    driver's start; `err.c` the names of the SDK's error codes.
  - `config/`: `FreeRTOSConfig.h`, `lwipopts.h`.
- `ports/esp-idf/`: the ESP32-S3, with every package. `port/` is espinel's
  (its commit 7919890) but for `os.c` and `net.c` (lwIP started by the first
  socket, through the linker's `--wrap`). `rake build` and `rake test:sim`
  with `BOARD=xiao_esp32s3` run in the image of its `docker/Dockerfile`
  (`rake image BOARD=xiao_esp32s3`).
  Under QEMU `esp_wifi_start` never returns, so a test there goes no further
  than Wi-Fi's absence and uses `Network::Ethernet`.
- `mbedtls` and `ssl_socket` have an ESP32 port only. Their C beside the
  `.rb` is left out of a firmware whose port has none (`programs.cmake`).
  ESP-IDF's `esp_aes_gcm_update` starts every call at a new block, so
  `mbedtls.c` gives it whole blocks and holds the rest back; its
  `update_ad` counts the last call's data alone, so there is one.
- `packages/<name>/`: `require "<name>"`. `<name>.rb` is every port's: what
  differs between chips it asks the C side, and it never branches on one.
  `include/mspinel_<name>.h` is the contract, `ports/<sdk>/` its C for one
  SDK (`ports/host/` for the host tests), and C beside the `.rb` is
  everyone's (network's waits and tries again there; a port only starts a
  join and tells how it stands). `tools/ffi_lint.rb` holds the Ruby to the
  contract. Their C is linked once and called by every VM, so it names none
  of Spinel's globals, and what it keeps for one program goes through `mspinel_vm_local`. Two programs may call it at
  once.
- `test/conformance/`: what every port must pass with the same snapshots
  (`rake test:sim` runs it whatever the `BOARD`). `test/sim/` is the
  RP2350's, `test/esp-idf/` the ESP32-S3's.
- `test/host/`, `test/host/c/`: see README's Tests. The stubs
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
