---
layout: doc
title: What is mspinel?
description: Ruby programs compiled ahead of time, as firmware for microcontrollers.
---

mspinel turns a Ruby program into firmware. [Spinel](https://github.com/matz/spinel),
an ahead-of-time compiler, translates the program to C, and the chip maker's
own SDK builds that C into native code, together with Spinel's runtime and
mspinel's packages. There is no interpreter on the chip, and mspinel is not
based on mruby.

```ruby
require "led"

loop do
  LED.toggle
  sleep 0.5
end
```

| Chip | Boards | Built on |
|---|---|---|
| RP2350 | Raspberry Pi Pico 2, Pico 2 W | Pico SDK, FreeRTOS, lwIP |
| ESP32-S3 | Seeed Studio XIAO ESP32S3 | ESP-IDF |
{: .matrix}

## What you get

- **One set of packages.** `require "gpio"`, `"i2c"` or `"network"` is the
  same on every chip. [Packages](../../packages/) shows which board has what.
- **Programs that move between boards.** `require "board"` names a board's
  pins, so a program doesn't need their numbers. See
  [Boards and pins](../../guides/boards/).
- **Several programs at once.** Each runs on either core with its own heap
  and garbage collector. See [Tasks](../../guides/tasks/).
- **A toolchain in Docker.** The SDKs, the compilers and the emulators come
  in development images.

## Status

mspinel is an early prototype, and anything may change. The packages are
tested on the host and, as far as the emulators model the hardware, on
emulated chips.

- **RP2350: a first run on a Pico 2 W.** The LED, the console over USB, the
  restart into BOOTSEL mode, and the board as an access point, which a
  device joined. Nothing has been run on a Pico 2. Joining a Wi-Fi network,
  traffic over Wi-Fi, `rake flash`, `rake monitor` and the erratum E9 have
  been tried neither on a board nor on the emulator, which does not model
  them.
- **ESP32-S3: the LED and the console over USB have run on a board.** An
  earlier version, before Spinel was last updated, also ran GPIO, PWM, UART,
  SPI, the pulse counter, the board as an access point with TCP over it, and
  cryptography. Joining a Wi-Fi network, TLS on a board, and I2C with a
  device on the bus have not been tried.

If the ESP32 is all you need, [espinel](https://espinel.pages.dev/) is the
project mspinel started from.
