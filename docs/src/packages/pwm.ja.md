---
layout: doc
title: pwm
description: 周波数とデューティ比を指定して、パルスを出力します。
---

```ruby
require "board"
require "pwm"

servo = PWM.new(Board::PIN_A, frequency: 50)
servo.pulse_width_us(1500)
```

## `PWM.new(pin, frequency: nil, duty: 50)`

`frequency:`を省略すると、ピンを確保するだけで出力は始まりません。

| メソッド | 説明 |
|---|---|
| `frequency(hz)` | 出力を始めるか、周波数を変えます。0にするとLowで止まります |
| `period_us(us)` | 周波数を、1周期の長さ（マイクロ秒）で指定します |
| `duty(percent)` | デューティ比を0から100で指定します |
| `pulse_width_us(us)` | デューティ比を、Highの長さ（マイクロ秒）で指定します |

## 使える数

| チップ | 出力 | 周波数 |
|---|---|---|
| RP2350 | 番号が16離れた2本のうち、どちらか1本 | GPIO0と1、2と3のように、2本ごとに1つ |
| ESP32-S3 | 任意のピンに8本 | 最大4種類 |
{: .matrix}

実現できない設定には`ArgumentError`が発生します。
