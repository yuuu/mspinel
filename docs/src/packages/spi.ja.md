---
layout: doc
title: spi
description: 全二重のSPIコントローラです。チップセレクトの制御も任せられます。
pins: [SPI_CIPO, SPI_CS, SPI_SCK, SPI_COPI]
---

```ruby
require "board"
require "spi"

spi = SPI.new(sck_pin: Board::SPI_SCK, copi_pin: Board::SPI_COPI,
              cipo_pin: Board::SPI_CIPO, cs_pin: Board::SPI_CS)
id = spi.transfer(0x9f, 3).byteslice(1, 3)  # フラッシュのJEDEC ID
```

## `SPI.new(sck_pin:, copi_pin:, cipo_pin:, cs_pin:, frequency: 1_000_000, mode: 0, first_bit: SPI::MSB_FIRST)`

必須なのは`sck_pin:`だけです。`cs_pin:`を指定すると、呼び出しのたびに自動でLowにします。省略した場合は、[`gpio`](../gpio/)で制御してください。

| メソッド | 説明 |
|---|---|
| `write(*outputs)` | 整数、整数の配列、文字列を送ります |
| `read(bytes)` | 0を送りながら読み出します |
| `transfer(outputs, additional_read_bytes = 0)` | `outputs`に続けて指定した数の0を送り、その間に受け取った全バイトを返します |
| `setmode(frequency:, mode:, first_bit:, cs_pin:)` | 渡した設定だけを変えます |

RP2350では、`sck_pin:`からユニットが決まります。ESP32-S3では、`unit:`に3を指定しない限りユニット2です。
