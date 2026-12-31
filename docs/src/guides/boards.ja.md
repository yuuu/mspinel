---
layout: doc
title: ボードとピン
description: プログラムから使えるピンの名前と、チップごとの違いです。
pins: all
---

どのRakeタスクでも、`BOARD=<名前>`でボードを選べます。プログラムで`require "board"`と書くと、選んだボードのピンを名前で使えます。

```ruby
require "board"
require "gpio"

button = GPIO.new(Board::PIN_A, GPIO::IN, GPIO::PULL_UP)
puts "#{Board::NAME}: #{button.read}"
```

| 定数 | `pico2`、`pico2_w` | `xiao_esp32s3` |
|---|---|---|
| `I2C_SDA`、`I2C_SCL` | GPIO4、5 | GPIO5、6（D4、D5） |
| `SPI_SCK`、`SPI_COPI` | GPIO18、19 | GPIO7、9（D8、D10） |
| `SPI_CIPO`、`SPI_CS` | GPIO16、17 | GPIO8、4（D9、D3） |
| `UART_UNIT` | 1 | 1 |
| `UART_TXD`、`UART_RXD` | GPIO8、9 | GPIO2、1（D1、D0） |
| `PIN_A`、`PIN_B` | GPIO14、15 | GPIO5、6（D4、D5） |
{: .matrix}

`NAME`はボードの名前、`CHIP`はチップの名前です。XIAOの`PIN_A`と`PIN_B`はI2Cのピンと共用なので、同時には使えません。

## ESP32-S3

どのピンも、どのペリフェラルにも使えます。SPIは、`unit:`に3を指定しない限りユニット2です。

## RP2350

**ピンごとに使えるユニットが決まっています。** RP2350では、各ペリフェラルを限られたピンにしかつなげません。`i2c`と`spi`はピンからユニットを判断するので、ユニットの指定は不要です。合わないピンを指定すると`ArgumentError`になります。

| | ユニット0 | ユニット1 |
|---|---|---|
| I2C SDA、SCL | GPIO0/1、4/5、8/9、12/13、16/17、20/21など | GPIO2/3、6/7、10/11、14/15、18/19、26/27 |
| SPI CIPO、SCK、COPI | GPIO0/2/3、4/6/7、16/18/19、20/22/23 | GPIO8/10/11、12/14/15、24/26/27 |
| UART TXD、RXD | GPIO0/1（コンソール）、12/13、16/17 | GPIO4/5、8/9、20/21、24/25 |
{: .matrix}

- **PWM：** GPIO0と1、2と3のように、隣り合う2本のピンは同じ周波数になります。番号が16離れた2本のピンは、片方しかPWMにできません。
- **パルスカウンタ：** 2本のピンは隣り合っている必要があります。
- **Preferences：** フラッシュに書き込む間は、両方のコアが止まります。セクタの消去を伴うときは約50ミリ秒かかります。
- **プルダウン：** 初期のRP2350では、浮いた入力ピンが内部プルダウンに逆らってHighのままになることがあります（エラッタE9）。入力専用のピンなら、`gpio`がこの問題を回避します。8.2 kΩ以下の外付けプルダウンなら確実です。

## ボードを追加する

`boards/`から近いボードのディレクトリをコピーし、`board.json`と`board.rb`を書き換えます。各ボードで定義する定数は[`boards/README.md`](https://github.com/yuuu/mspinel/blob/main/boards/README.md)にあります。
