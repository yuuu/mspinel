---
layout: home
title: RP2350とESP32-S3で動く、コンパイルするRuby
home:
  title: "Rubyをコンパイルして、\nマイコンで動かす。"
  tagline: mspinelは、RubyプログラムをSpinelでネイティブコードにコンパイルし、マイコンのファームウェアを作ります。マイコンが変わっても、同じコードが動きます。
  action: 最初のファームウェアを作る
  same:
    title: マイコンが変わっても、同じコードが動く
    text: ボード上のLEDを点滅させるプログラムです。LEDのつなぎ方はボードごとに違いますが、コードを書き換える必要はありません。変えるのは、ビルドするときの<code>BOARD=</code>だけです。
    led:
      wifi: このボードのLEDは、Wi-Fiチップにつながっています。
      high: このボードのLEDはGPIO%{pin}につながっていて、Highで点灯します。
      low: このボードのLEDはGPIO%{pin}につながっていて、Lowで点灯します。
  path:
    title: Spinelで、Rubyからファームウェアへ
    steps:
      - name: main.rb
        text: Rubyでプログラムを書きます。
      - name: Spinel
        text: プログラム全体を、事前にCへ変換します。
      - name: sdk
        text: チップメーカーのSDKが、Cをネイティブコードにビルドします。
      - name: ファームウェア
        text: チップ上で直接動きます。インタプリタはありません。
  packages: 用途から選ぶパッケージ
  status:
    title: まだ初期のプロトタイプです
    text: 今後、大きく変わる可能性があります。これまでに動作を確認した範囲は次のとおりです。
    chips:
      - name: RP2350
        text: Raspberry Pi Pico 2とPico 2 W。Pico SDK、FreeRTOS、lwIPの上で動きます。エミュレータのrp2350simでテストしています。Pico 2 Wの実機では、LED、コンソール、アクセスポイントが動作しました。Pico 2の実機は未確認です。
      - name: ESP32-S3
        text: Seeed Studio XIAO ESP32S3。ESP-IDFの上で動きます。QEMUでテストしています。実機ではLEDとコンソールが動作し、以前のバージョンではさらに多くの機能を確認しました。TLSと暗号はこちらだけで使えます。
---
