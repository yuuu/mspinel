---
layout: doc
title: Limits
description: What differs from Ruby on a PC, and how much memory a program has.
---

## Ruby

- **Spinel compiles the whole program ahead of time**, so the program has to
  be one that Spinel can compile.
- **Integers are 32-bit.**
- **There is no `Thread` and no `Fiber`.** Use [tasks](../tasks/) to run code
  at the same time.
- **There are no files.** Keep small values with
  [`preferences`](../../packages/preferences/).

## Memory

| Board | Free for programs |
|---|---|
| Pico 2 | about 390 KB |
| ESP32-S3, without PSRAM | about 320 KB |

There is less with Wi-Fi on.

- **The main program's stack is 32 KB.** A recursion that goes too deep
  raises `SystemStackError` before the end of the stack.
- **`GC.start` does not reclaim objects made by top-level code.** Work done
  inside methods is reclaimed.

`Memory.report` shows the heap, the stack and the collector while a program
runs. See [`memory`](../../packages/memory/).

## Emulators

- **rp2350sim** runs slower than the chip: a second of `sleep` can take
  several. It does not model Wi-Fi.
- **QEMU** runs the ESP32-S3 without Wi-Fi. It has an Ethernet instead, which
  `Network::Ethernet` uses.
