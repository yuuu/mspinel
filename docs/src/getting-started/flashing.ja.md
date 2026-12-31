---
layout: doc
title: ボードへの書き込み
description: USB経由でファームウェアを書き込み、ボードのコンソールを表示します。
---

```sh
bundle exec rake flash     # ビルドしてボードに書き込む
bundle exec rake monitor   # ボードのコンソールを表示する
```

どちらもDockerではなくホストPC上で動きます。シリアルポートは自動で見つけますが、`PORT=<デバイス>`で指定もできます。モニタはCtrl-]で終了します。

## Raspberry Pi Pico 2とPico 2 W

**初めて書き込むとき**は、BOOTSELボタンを押しながらボードを接続します。`RP2350`という名前のドライブとして認識され、`rake flash`がそこへファームウェアをコピーします。2回目からは、mspinelが動いているボードなら自動でこのモードに切り替わります。

ドライブが自動でマウントされない環境では、`DRIVE=<ディレクトリ>`で場所を指定するか、`picotool`をインストールしてください。`picotool`があれば、そちらを使って書き込みます。

モニタでCtrl-T Ctrl-Bを押すと、ボードがBOOTSELモードで再起動します。

コンソールは、USBとUART0（GPIO0と1、115200 baud）の両方に出力されます。PCにつないだボードは、端末が接続されるまで最大3秒待ってからプログラムを始めるので、`rake flash monitor`で最初の出力を見逃すことはありません。

## XIAO ESP32S3

```sh
bundle exec rake flash monitor BOARD=xiao_esp32s3
```

[esp_flash](https://github.com/yuuu/esp_flash) gemがUSB経由でファームウェアを書き込みます。モニタは、起動時にボードを再起動します。

## パニックが起きたら

パニックが起きると、`*** PANIC ***`という表示とコード上のアドレスが出力されます。`rake addr2line`で、そのアドレスに対応する行がわかります。

```sh
bundle exec rake addr2line ADDRS='0x1000760a 0x1002c085'
```
