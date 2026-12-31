---
layout: doc
title: mspinelとは
description: Rubyプログラムを事前コンパイルして、マイコンのファームウェアにします。
---

mspinelは、Rubyプログラムをファームウェアに変換します。事前コンパイラの[Spinel](https://github.com/matz/spinel)がプログラムをCに変換し、チップメーカーのSDKが、Spinelのランタイムやmspinelのパッケージとあわせてネイティブコードにビルドします。チップ上にインタプリタはなく、mrubyをベースにしたものでもありません。

```ruby
require "led"

loop do
  LED.toggle
  sleep 0.5
end
```

| チップ | ボード | 土台 |
|---|---|---|
| RP2350 | Raspberry Pi Pico 2、Pico 2 W | Pico SDK、FreeRTOS、lwIP |
| ESP32-S3 | Seeed Studio XIAO ESP32S3 | ESP-IDF |
{: .matrix}

## 特徴

- **パッケージは全チップ共通です。** `require "gpio"`、`"i2c"`、`"network"`などの使い方は、どのチップでも同じです。ボードごとの対応状況は[パッケージ](../../packages/)にまとめています。
- **プログラムを別のボードへ移せます。** `require "board"`でピンを名前で参照できるので、番号を書く必要がありません。詳しくは[ボードとピン](../../guides/boards/)をご覧ください。
- **複数のプログラムを同時に動かせます。** それぞれが専用のヒープとガベージコレクタを持ち、どちらのコアでも動きます。詳しくは[タスク](../../guides/tasks/)をご覧ください。
- **開発環境はDockerにまとまっています。** SDK、コンパイラ、エミュレータは開発用イメージに入っています。

## 現在の状況

mspinelは初期のプロトタイプで、今後大きく変わる可能性があります。パッケージは、ホストPCと、エミュレータが対応している範囲でエミュレートしたチップ上でテストしています。

- **RP2350は、Pico 2 Wの実機で動かし始めたところです。** LED、USBのコンソール、BOOTSELモードでの再起動、アクセスポイント（端末からの接続まで）が動作しました。Pico 2の実機では、まだ何も動かしていません。Wi-Fiネットワークへの接続、Wi-Fi経由の通信、`rake flash`、`rake monitor`、エラッタE9は、エミュレータが対応しておらず、実機でも未確認です。
- **ESP32-S3は、LEDとUSBのコンソールが実機で動きました。** 直近のSpinel更新より前のバージョンでは、GPIO、PWM、UART、SPI、パルスカウンタ、アクセスポイントとその上のTCP通信、暗号も動作しました。Wi-Fiネットワークへの接続、実機でのTLS、デバイスをつないだI2Cは未確認です。

ESP32だけで十分なら、mspinelの元になった[espinel](https://espinel.pages.dev/)もあります。
