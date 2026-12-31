---
layout: doc
title: i2c
description: 7ビットアドレスのI2Cコントローラです。書き込み、読み出し、書き込みに続く読み出し、バスのスキャンができます。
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

ユニットの指定は不要です。RP2350ではピンからユニットが決まり、ESP32-S3ではどのピンも使えます。組み合わせられないピンを指定すると`ArgumentError`になります。

| メソッド | 説明 |
|---|---|
| `write(addr, *outputs)` | 整数、整数の配列、文字列を送り、送ったバイト数を返します |
| `read(addr, bytes, *outputs)` | `outputs`があれば先に送り、リピーテッドスタートに続けて読み出します |
| `scan` | 0x08から0x77のうち、応答のあったアドレスを返します |

## 通信に失敗したとき

デバイスが応答しないときや、通信に1秒以上かかったときは`IOError`が発生します。メッセージにはアドレスが入ります。
