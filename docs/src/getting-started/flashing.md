---
layout: doc
title: Flashing a board
description: Write the firmware over USB and read the board's console.
---

```sh
bundle exec rake flash     # build, and write it to the board
bundle exec rake monitor   # show the board's console
```

Both run on the host, not in Docker. They find the board's serial port by
themselves, or take `PORT=<device>`. In the monitor, Ctrl-] quits.

## Raspberry Pi Pico 2 and Pico 2 W

**The first time**, hold the board's BOOTSEL button while plugging it in. It
shows up as a drive named `RP2350`, and `rake flash` copies the firmware to
it. After that, a board running mspinel restarts into that mode by itself.

If the drive is not mounted automatically, name it with `DRIVE=<dir>`, or
install `picotool`, which is then used instead.

In the monitor, Ctrl-T Ctrl-B restarts the board into BOOTSEL mode.

The console is on USB and on UART0 (GPIO0 and 1, 115200 baud) at once. A
board plugged into a computer waits up to 3 seconds for a terminal before it
starts the program, so `rake flash monitor` misses nothing.

## XIAO ESP32S3

```sh
bundle exec rake flash monitor BOARD=xiao_esp32s3
```

The [esp_flash](https://github.com/yuuu/esp_flash) gem writes the firmware
over USB, and the monitor restarts the board as it starts.

## When the program panics

A panic prints `*** PANIC ***` with addresses in the code. `rake addr2line`
names the lines they stand for:

```sh
bundle exec rake addr2line ADDRS='0x1000760a 0x1002c085'
```
