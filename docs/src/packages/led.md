---
layout: doc
title: led
description: The board's own LED, wherever the board has it.
---

```ruby
require "led"

loop do
  LED.toggle
  sleep 0.5
end
```

| Method | What it does |
|---|---|
| `LED.on`, `LED.off` | light it, or put it out |
| `LED.toggle` | changes it |
| `LED.write(lit)` | takes true or false |
| `LED.on?` | whether this program has lit it |

On most boards the LED is on a GPIO. On a Pico 2 W it is behind the Wi-Fi
chip, whose driver the first call starts. That takes about a second.
