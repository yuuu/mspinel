---
layout: doc
title: gpio
description: A pin written and read as 0 or 1.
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

- `mode` is `GPIO::IN`, `GPIO::OUT` or `GPIO::IN_OUT`.
- `pull` is `GPIO::PULL_UP`, `GPIO::PULL_DOWN` or `GPIO::PULL_NONE`.

| Method | What it does |
|---|---|
| `high`, `low` | drive the pin |
| `write(level)` | drives it to 0 or 1 |
| `read` | answers 0 or 1 |
| `high?` | whether it reads 1 |

For the LED on the board, use [`led`](../led/): it knows the pin and the
level that lights it. On an RP2350, read about
[pull-downs](../../guides/boards/#rp2350) first.
