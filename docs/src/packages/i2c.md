---
layout: doc
title: i2c
description: "An I2C controller with 7-bit addresses: write, read, write then read, and a scan of the bus."
pins: [I2C_SDA, I2C_SCL]
---

```ruby
require "board"
require "i2c"

i2c = I2C.new(sda_pin: Board::I2C_SDA, scl_pin: Board::I2C_SCL)
i2c.write(0x3C, 0x00, 0xAF)
p i2c.scan  # => [60]
```

## `I2C.new(scl_pin:, sda_pin:, frequency: 100_000)`

Leave the unit out. On the RP2350 the pins tell which one it is, and the
ESP32-S3 takes any pins. Pins that do not belong together raise
`ArgumentError`.

| Method | What it does |
|---|---|
| `write(addr, *outputs)` | sends Integers, Arrays of them and Strings; answers the number of bytes |
| `read(addr, bytes, *outputs)` | writes the outputs first, if any, then reads after a repeated start |
| `scan` | the addresses from 0x08 to 0x77 that answer |

## When a transfer fails

A device that does not answer, or a transfer longer than one second, raises
`IOError` with the address in its message.
