---
layout: doc
title: Examples
description: Programs ready to build, in the repository's examples directory.
---

```sh
bundle exec rake flash monitor PROJECT=examples/blink
```

| Example | What it does |
|---|---|
| `blink` | blinks the board's own LED |
| `hello` | plain Ruby, and `Memory.report` |
| `tasks` | two programs at once, one on each core: one blinks, the other counts primes and reports through a queue |
| `encoder` | counts a quadrature encoder on `PIN_A` and `PIN_B` |
| `oled` | an animation on a 128x64 SSD1306 OLED on the I2C pins |
| `lidar` | a radar of what a YDLIDAR X2 on the UART sees, on that OLED |
| `wifi_ap` | makes the board an access point that echoes UDP |
| `wifi_http` | joins Wi-Fi, fetches a page and serves one that switches the LED |
| `mqtt` | publishes to an MQTT broker, and switches the LED on its messages |
| `wifi_https` | fetches a page over TLS (ESP32-S3) |
| `aws_iot` | talks to AWS IoT Core over MQTT with TLS and the thing's certificate (ESP32-S3) |

The Wi-Fi examples need `BOARD=pico2_w` or `BOARD=xiao_esp32s3`.

`wifi_http`, `mqtt`, `wifi_https` and `aws_iot` read a `config.rb`, which git
ignores. Copy their `config.example.rb` first:

```sh
cp examples/mqtt/config.example.rb examples/mqtt/config.rb
```

The sources are on
[GitHub](https://github.com/yuuu/mspinel/tree/main/examples).
