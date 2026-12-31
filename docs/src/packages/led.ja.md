---
layout: doc
title: led
description: ボード上のLEDを、接続先を気にせずに操作します。
---

```ruby
require "led"

loop do
  LED.toggle
  sleep 0.5
end
```

| メソッド | 説明 |
|---|---|
| `LED.on`、`LED.off` | 点灯、消灯します |
| `LED.toggle` | 点灯と消灯を切り替えます |
| `LED.write(lit)` | `true`で点灯、`false`で消灯します |
| `LED.on?` | このプログラムが点灯させていれば`true`を返します |

多くのボードでは、LEDはGPIOにつながっています。Pico 2 WではWi-Fiチップにつながっているため、最初の呼び出しでドライバを起動します。これには約1秒かかります。
