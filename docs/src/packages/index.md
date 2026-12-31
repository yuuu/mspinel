---
layout: doc
title: Packages
description: What require finds, and which board has it.
---

`require "<name>"` finds the packages that come with mspinel. A package has
the same interface on every board that has it.

| Package | Pico 2 | Pico 2 W | XIAO ESP32S3 |
|---|---|---|---|
| [`gpio`](gpio/), [`led`](led/), [`pwm`](pwm/), [`pulse_counter`](pulse_counter/) | Yes | Yes | Yes |
| [`i2c`](i2c/), [`spi`](spi/), [`uart`](uart/) | Yes | Yes | Yes |
| [`machine`](machine/), [`memory`](memory/), [`preferences`](preferences/), [`task`](task/) | Yes | Yes | Yes |
| [`network`](network/), [`net/mqtt`](net-mqtt/) | No Wi-Fi | Yes | Yes |
| [`ssl_socket`](ssl_socket/), [`mbedtls`](mbedtls/) | No | No | Yes |
{: .matrix}

Spinel's own library, `socket` among it, is found the same way.

## Where the interfaces come from

The peripheral packages follow the
[peripheral interface guide](https://github.com/mruby/microcontroller-peripheral-interface-guide)
that mruby and mruby/c share. `network`, `net/mqtt` and `pulse_counter` follow
[PicoRuby](https://github.com/picoruby/picoruby)'s.

## Errors

A setting the chip refuses raises `ArgumentError`. A transfer that fails
raises `IOError`.
