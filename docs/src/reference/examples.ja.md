---
layout: doc
title: サンプル集
description: リポジトリのexamplesディレクトリにある、すぐにビルドできるプログラムです。
---

```sh
bundle exec rake flash monitor PROJECT=examples/blink
```

| サンプル | 内容 |
|---|---|
| `blink` | ボード上のLEDを点滅させます |
| `hello` | 基本的なRubyのコードと`Memory.report`です |
| `tasks` | 2つのコアで別々のプログラムを動かします。片方はLEDを点滅させ、もう片方は素数を数えてキューで報告します |
| `encoder` | `PIN_A`と`PIN_B`につないだロータリーエンコーダを数えます |
| `oled` | I2Cのピンにつないだ128x64のSSD1306 OLEDに、アニメーションを表示します |
| `lidar` | UARTにつないだYDLIDAR X2の測定結果を、同じOLEDにレーダー表示します |
| `wifi_ap` | ボードをアクセスポイントにして、UDPをそのまま返します |
| `wifi_http` | Wi-Fiに接続してページを取得し、LEDを操作できるページを配信します |
| `mqtt` | MQTTブローカーにメッセージを送り、受け取ったメッセージでLEDを切り替えます |
| `wifi_https` | TLSでページを取得します（ESP32-S3） |
| `aws_iot` | TLSとモノの証明書を使い、MQTTでAWS IoT Coreと通信します（ESP32-S3） |

Wi-Fiのサンプルには、`BOARD=pico2_w`か`BOARD=xiao_esp32s3`が必要です。

`wifi_http`、`mqtt`、`wifi_https`、`aws_iot`は`config.rb`を読み込みます。このファイルはgitの管理対象外なので、先に`config.example.rb`をコピーして作ってください。

```sh
cp examples/mqtt/config.example.rb examples/mqtt/config.rb
```

ソースコードは[GitHub](https://github.com/yuuu/mspinel/tree/main/examples)にあります。
