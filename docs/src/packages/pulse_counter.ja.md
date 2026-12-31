---
layout: doc
title: pulse_counter
description: ロータリーエンコーダのパルスを、ハードウェアで数えます。
pins: [PIN_A, PIN_B]
---

```ruby
require "board"
require "pulse_counter"

encoder = PulseCounter.new(Board::PIN_A, Board::PIN_B)
loop do
  puts encoder.count
  sleep 0.5
end
```

## `PulseCounter.new(pin_a, pin_b, glitch_ns: 1000, pull_up: true)`

A相とB相の両方のエッジを数えるので（4逓倍）、エンコーダの1パルスが4カウントになります。A相がB相より進んでいるときに増えます。符号を逆にするには、ピンを入れ替えます。

| メソッド | 説明 |
|---|---|
| `count` | 開始時または最後の`clear`からのカウントを、符号付きで返します |
| `clear` | カウントを0に戻します |

`glitch_ns`より短いパルスは無視します。0にするとフィルタは無効です。`pull_up: false`にすると、内部プルアップを使いません。

## チップごとの違い

- **RP2350：** 2本のピンは隣り合っている必要があります。最大12個、Pico 2 Wでは最大8個使えます。
- **ESP32-S3：** 任意の2本を使えます。最大4個使えます。
