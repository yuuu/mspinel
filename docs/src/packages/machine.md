---
layout: doc
title: machine
description: The board's own number, a sleep and a restart.
---

```ruby
require "machine"

puts Machine.unique_id
Machine.sleep(0.5)
```

| Method | What it does |
|---|---|
| `Machine.unique_id` | hexadecimal digits: the serial number of an RP2350, the MAC address of an ESP32-S3 |
| `Machine.sleep(seconds)` | waits as `sleep` does; fractions are fine |
| `Machine.reset` | restarts the chip, and does not return |
