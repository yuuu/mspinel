---
layout: doc
title: パッケージ
description: requireで使えるパッケージと、ボードごとの対応状況です。
---

mspinelに付属するパッケージは、`require "<名前>"`で使えます。対応しているボードなら、使い方はどれも同じです。

| パッケージ | Pico 2 | Pico 2 W | XIAO ESP32S3 |
|---|---|---|---|
| [`gpio`](gpio/)、[`led`](led/)、[`pwm`](pwm/)、[`pulse_counter`](pulse_counter/) | 対応 | 対応 | 対応 |
| [`i2c`](i2c/)、[`spi`](spi/)、[`uart`](uart/) | 対応 | 対応 | 対応 |
| [`machine`](machine/)、[`memory`](memory/)、[`preferences`](preferences/)、[`task`](task/) | 対応 | 対応 | 対応 |
| [`network`](network/)、[`net/mqtt`](net-mqtt/) | Wi-Fiなし | 対応 | 対応 |
| [`ssl_socket`](ssl_socket/)、[`mbedtls`](mbedtls/) | 非対応 | 非対応 | 対応 |
{: .matrix}

`socket`など、Spinelの標準ライブラリも同じように`require`できます。

## 準拠しているインターフェース

ペリフェラルのパッケージは、mrubyとmruby/cに共通の[ペリフェラルインターフェースガイド](https://github.com/mruby/microcontroller-peripheral-interface-guide)に沿っています。`network`、`net/mqtt`、`pulse_counter`は[PicoRuby](https://github.com/picoruby/picoruby)に合わせています。

## エラー

チップが受け付けない設定には`ArgumentError`、通信の失敗には`IOError`が発生します。
