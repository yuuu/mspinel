---
layout: doc
title: preferences
description: Small Strings kept in flash, across resets and power cuts.
---

```ruby
require "preferences"

store = Preferences.new("app")
boots = (store["boots"] || "0").to_i + 1
store["boots"] = boots.to_s
puts "boot #{boots}"
```

| Method | What it does |
|---|---|
| `store[key]` | the value, or nil when there is none |
| `store[key] = value` | writes it; it is in the flash once this returns |
| `store.delete(key)` | removes it |

A namespace and a key are at most 15 bytes, and a value up to 1023 bytes. A
power cut in the middle of a write leaves the old value or the new one.

On an RP2350 a write stops both cores while the flash is written, about 50 ms
when a sector is erased. Values stay when you flash a new firmware.
