---
layout: doc
title: Rakeタスク
description: bundle exec rakeで実行できるタスクと、指定できる変数です。
---

| タスク | 説明 |
|---|---|
| `rake image` | ボードのSDKに合わせた開発用イメージを作ります |
| `rake build` | ファームウェアを`build/<ボード>/`にビルドします |
| `rake sim[秒数]` | ビルドしてエミュレータで動かします。デフォルトは15秒です |
| `rake flash` | ビルドしてボードに書き込みます |
| `rake monitor` | ボードのコンソールを表示します |
| `rake size` | ファームウェアのメモリ使用量を表示します |
| `rake c` | Spinelが生成したCを表示します |
| `rake addr2line` | `ADDRS`で渡したアドレスに対応するコードを表示します。パニックの調査に使います |
| `rake test` | [テスト](../tests/)を実行します |
| `rake format`、`rake lint` | CとRubyのコードを整形、または検査します |
| `rake clean` | ビルドディレクトリを削除します |

ほかのタスクは`bundle exec rake -T`で確認できます。

## 変数

| 変数 | 説明 |
|---|---|
| `BOARD` | ボード。`pico2`（デフォルト）、`pico2_w`、`xiao_esp32s3` |
| `PROJECT` | ビルドする`main.rb`のあるディレクトリ |
| `PORT` | ボードのシリアルポート。自動で見つからないときに指定します |
| `DRIVE` | PicoのBOOTSELドライブ。自動で見つからないときに指定します |
| `SIM_ARGS` | rp2350simに渡す引数 |
| `SPINEL_CHECKOUT` | Spinelの場所。省略すると`../spinel`です |

`SIM_ARGS`を使うと、エミュレートしたRP2350のバスにデバイスをつなげます。

```sh
bundle exec rake sim SIM_ARGS="-i2c-preset 0:bme280@0x76"
```
