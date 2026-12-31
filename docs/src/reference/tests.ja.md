---
layout: doc
title: テスト
description: mspinelのパッケージを、ボードなしでテストする方法です。
---

```sh
bundle exec rake test        # 両方を実行する
bundle exec rake test:host   # ホストで実行する
bundle exec rake test:sim    # エミュレータで実行する
```

## ホストでのテスト

`test:host`は、パッケージのCをスタブに置き換えて、Rubyの部分をテストします（`test/host/`）。チップを必要としないCのコードは、アドレスと未定義動作のサニタイザを有効にしてテストします（`test/host/c/`）。`TESTS='spi heap'`のように指定すると、一部だけを実行できます。

## エミュレータでのテスト

`test:sim`は、プログラムを1つずつファームウェアとして動かし、出力を`<名前>.expected`と比べます。

| ディレクトリ | 実行環境 |
|---|---|
| `test/conformance/` | すべてのチップ。どれも同じ結果になる必要があります |
| `test/sim/` | RP2350（rp2350sim） |
| `test/esp-idf/` | ESP32-S3（QEMU） |

```sh
bundle exec rake test:sim TESTS=test/sim/gpio.rb
bundle exec rake test:sim TESTS=test/sim/new.rb REGEN=1   # 期待値を書き出す
bundle exec rake test:sim BOARD=xiao_esp32s3
```

プログラムに`# sim: <引数>`と書くと、RP2350のバスにデバイスをつなげます。QEMUでは、`# beside: <スクリプト>`で別のRubyプログラムを並行して動かせます。
