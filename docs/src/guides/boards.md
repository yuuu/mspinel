---
layout: doc
title: Boards and pins
description: The pins a program gets from the board, and what differs between the chips.
pins: all
---

`BOARD=<name>` picks the board for every Rake task. In a program,
`require "board"` gives that board's pins:

```ruby
require "board"
require "gpio"

button = GPIO.new(Board::PIN_A, GPIO::IN, GPIO::PULL_UP)
puts "#{Board::NAME}: #{button.read}"
```

| Constant | `pico2`, `pico2_w` | `xiao_esp32s3` |
|---|---|---|
| `I2C_SDA`, `I2C_SCL` | GPIO4, 5 | GPIO5, 6 (D4, D5) |
| `SPI_SCK`, `SPI_COPI` | GPIO18, 19 | GPIO7, 9 (D8, D10) |
| `SPI_CIPO`, `SPI_CS` | GPIO16, 17 | GPIO8, 4 (D9, D3) |
| `UART_UNIT` | 1 | 1 |
| `UART_TXD`, `UART_RXD` | GPIO8, 9 | GPIO2, 1 (D1, D0) |
| `PIN_A`, `PIN_B` | GPIO14, 15 | GPIO5, 6 (D4, D5) |
{: .matrix}

`NAME` and `CHIP` are the names of the board and its chip. On the XIAO,
`PIN_A` and `PIN_B` are the I2C pins too, so use one or the other.

## ESP32-S3

Any pin works for any peripheral. SPI is unit 2 unless `unit:` says 3.

## RP2350

**Pins belong to units.** The chip wires each peripheral to a few pins.
`i2c` and `spi` tell the unit from the pins, so leave it out. A pin that does
not fit raises `ArgumentError`.

| | Unit 0 | Unit 1 |
|---|---|---|
| I2C SDA, SCL | GPIO0/1, 4/5, 8/9, 12/13, 16/17, 20/21, ... | GPIO2/3, 6/7, 10/11, 14/15, 18/19, 26/27 |
| SPI CIPO, SCK, COPI | GPIO0/2/3, 4/6/7, 16/18/19, 20/22/23 | GPIO8/10/11, 12/14/15, 24/26/27 |
| UART TXD, RXD | GPIO0/1 (the console), 12/13, 16/17 | GPIO4/5, 8/9, 20/21, 24/25 |
{: .matrix}

- **PWM:** GPIO0 and 1 share a frequency, as do 2 and 3 and so on. Of two
  pins 16 apart, only one can be a PWM.
- **Pulse counter:** the two pins must be side by side.
- **Preferences:** a write stops both cores while the flash is written, about
  50 ms when a sector is erased.
- **Pull-downs:** on early RP2350s, an input that floats can hold itself high
  against the internal pull-down (erratum E9). `gpio` works around it for a
  pin that is an input only. An external pull-down of 8.2 kΩ or less always
  works.

## Add a board

Copy the nearest directory in `boards/` and change its `board.json` and
`board.rb`. [`boards/README.md`](https://github.com/yuuu/mspinel/blob/main/boards/README.md)
lists the constants every board defines.
