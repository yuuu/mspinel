---
layout: doc
title: gpio
description: ピンを0か1で読み書きします。
---

```ruby
require "board"
require "gpio"

button = GPIO.new(Board::PIN_A, GPIO::IN, GPIO::PULL_UP)
output = GPIO.new(Board::PIN_B, GPIO::OUT)
loop do
  output.write(button.read)
  sleep 0.01
end
```

## `GPIO.new(pin, mode, pull = GPIO::PULL_NONE)`

- `mode`は`GPIO::IN`、`GPIO::OUT`、`GPIO::IN_OUT`のいずれかです。
- `pull`は`GPIO::PULL_UP`、`GPIO::PULL_DOWN`、`GPIO::PULL_NONE`のいずれかです。

| メソッド | 説明 |
|---|---|
| `high`、`low` | HighまたはLowを出力します |
| `write(level)` | 0か1を出力します |
| `read` | 0か1を返します |
| `high?` | 読み取った値が1なら`true`を返します |

ボード上のLEDには[`led`](../led/)を使ってください。LEDのピンと、点灯するレベルを自動で選びます。RP2350で入力を使う前に、[プルダウンの注意点](../../guides/boards/#rp2350)もご確認ください。
