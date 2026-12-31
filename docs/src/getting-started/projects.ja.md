---
layout: doc
title: プロジェクト
description: プログラムを構成するファイルと、外部に置いたパッケージの使い方です。
---

プロジェクトは、`main.rb`を置いたディレクトリです。場所はどこでも構いません。

```sh
bundle exec rake flash monitor PROJECT=../rover
```

`PROJECT`を省略すると、mspinel自身の`lib/main.rb`をビルドします。

```
rover/
├── main.rb         # プログラム本体
├── sensor.rb       # require_relative "sensor"で読み込む
├── tasks/
│   └── worker.rb   # Task.new(:worker)で起動する別のプログラム
└── spin.toml       # 自作パッケージのパス
```

必須なのは`main.rb`だけです。`require`と`require_relative`はコンパイル時に解決されるので、プログラムが使うファイルはすべてファームウェアに入ります。`tasks/`の中のプログラムについては、[タスク](../../guides/tasks/)で説明しています。

## 自作のパッケージを使う

別の場所に置いたパッケージも使えます。`main.rb`の隣に`spin.toml`を作り、パスを書きます。

```toml
[dependencies]
motor = { path = "../packages/motor" }
```

これで`require "motor"`が`../packages/motor/motor.rb`を読み込み、パッケージの`.c`ファイルもファームウェアに組み込まれます。Gitやパッケージインデックスの依存は指定できません。リポジトリの`test/path_deps/app`に、実際に動く例があります。

## 生成されたCを見る

```sh
bundle exec rake c PROJECT=../rover               # main.rb
bundle exec rake c PROJECT=../rover TASK=worker   # tasks/worker.rb
```
