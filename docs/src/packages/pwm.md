---
layout: doc
title: pwm
description: An output with a frequency and a duty cycle.
---

```ruby
require "board"
require "pwm"

servo = PWM.new(Board::PIN_A, frequency: 50)
servo.pulse_width_us(1500)
```

## `PWM.new(pin, frequency: nil, duty: 50)`

Without `frequency:`, the pin is taken but the output does not start.

| Method | What it does |
|---|---|
| `frequency(hz)` | starts the output or changes its frequency; 0 stops it, low |
| `period_us(us)` | the same, by the length of a cycle |
| `duty(percent)` | sets the duty cycle, 0 to 100 |
| `pulse_width_us(us)` | the same, by how long the output is high |

## How many there are

| Chip | Outputs | Frequencies |
|---|---|---|
| RP2350 | of two pins 16 apart, one | one for each pair: GPIO0 and 1, 2 and 3, ... |
| ESP32-S3 | 8, on any pins | up to 4 |
{: .matrix}

A setting that cannot be had raises `ArgumentError`.
