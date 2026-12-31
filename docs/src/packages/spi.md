---
layout: doc
title: spi
description: A full-duplex SPI controller, with or without a chip select.
pins: [SPI_CIPO, SPI_CS, SPI_SCK, SPI_COPI]
---

```ruby
require "board"
require "spi"

spi = SPI.new(sck_pin: Board::SPI_SCK, copi_pin: Board::SPI_COPI,
              cipo_pin: Board::SPI_CIPO, cs_pin: Board::SPI_CS)
id = spi.transfer(0x9f, 3).byteslice(1, 3)  # a flash chip's JEDEC ID
```

## `SPI.new(sck_pin:, copi_pin:, cipo_pin:, cs_pin:, frequency: 1_000_000, mode: 0, first_bit: SPI::MSB_FIRST)`

Only `sck_pin:` is required. A `cs_pin:` is driven low for each call; without
one, drive the chip select yourself with [`gpio`](../gpio/).

| Method | What it does |
|---|---|
| `write(*outputs)` | sends Integers, Arrays of them and Strings |
| `read(bytes)` | reads while zeros go out |
| `transfer(outputs, additional_read_bytes = 0)` | sends the outputs, then that many zeros; answers every byte that came in |
| `setmode(frequency:, mode:, first_bit:, cs_pin:)` | changes the settings given |

On the RP2350 `sck_pin:` tells the unit. On the ESP32-S3 it is unit 2 unless
`unit:` says 3.
