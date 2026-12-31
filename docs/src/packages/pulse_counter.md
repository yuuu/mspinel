---
layout: doc
title: pulse_counter
description: A quadrature encoder, counted in hardware.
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

Every edge of both phases counts, so an encoder line is 4 counts. The count
goes up while A leads B. Swap the pins to turn the sign around.

| Method | What it does |
|---|---|
| `count` | the count since the start or the last `clear`, signed |
| `clear` | sets it back to 0 |

`glitch_ns` is the shortest pulse that counts, and 0 turns the filter off.
`pull_up: false` leaves the pins' pull-ups off.

## On each chip

- **RP2350:** the two pins must be side by side. There are twelve counters,
  or eight on a Pico 2 W.
- **ESP32-S3:** any two pins work. There are four counters.
