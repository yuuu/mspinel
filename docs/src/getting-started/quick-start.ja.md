---
layout: doc
title: クイックスタート
description: Rubyプログラムをビルドし、エミュレータで動かしてから、ボードに書き込みます。
---

## 必要なもの

- Docker
- Ruby（`.ruby-version`に書かれたバージョン）とBundler。Rakeタスクの実行に使います
- mspinelの隣に置いたSpinelのチェックアウト。`.spinel-version`に書かれたコミットを使います

```sh
git clone https://github.com/matz/spinel
git clone https://github.com/yuuu/mspinel
git -C spinel checkout "$(cat mspinel/.spinel-version)"
cd mspinel
bundle install
```

Spinelを別の場所に置く場合は、`SPINEL_CHECKOUT`にパスを指定します。

## 開発用イメージを作る

```sh
bundle exec rake image
```

イメージには、SDK、コンパイラ、エミュレータ、Spinelが入ります。SDKごとに別のイメージを使うため、ESP32-S3向けにはもう1つ作ります。

```sh
bundle exec rake image BOARD=xiao_esp32s3
```

## ボードなしで動かす

```sh
bundle exec rake sim PROJECT=examples/hello
```

`examples/hello/main.rb`をビルドし、エミュレートしたRP2350で15秒間実行します。長く動かすときは`rake sim[30]`のように秒数を指定します。

## ボードで動かす

```sh
bundle exec rake flash monitor PROJECT=examples/blink
```

ファームウェアをビルドし、USB経由でボードに書き込んで、コンソールを表示します。Picoに初めて書き込むときは、BOOTSELボタンを押しながら接続してください。詳しくは[ボードへの書き込み](../flashing/)をご覧ください。

どのタスクでも、`BOARD=pico2`（デフォルト）、`BOARD=pico2_w`、`BOARD=xiao_esp32s3`でボードを選べます。

## 次に読むページ

- [プロジェクト](../projects/)：自分のプログラムを専用のディレクトリに置く方法
- [ボードとピン](../../guides/boards/)：ピンの配置と、チップごとの違い
- [サンプル集](../../reference/examples/)：すぐに動かせるプログラム
