---
layout: doc
title: タスク
description: 複数のRubyプログラムを、2つのコアで同時に動かします。
---

`main.rb`の隣に置いた`tasks/<名前>.rb`は、独立したプログラムとしてファームウェアに組み込まれます。`Task.new(:名前)`で、FreeRTOSのタスクとして起動します。

```ruby
# main.rb
require "task"

results = Task::Queue.new(:results)
worker = Task.new(:worker, core: 1)   # tasks/worker.rb
puts results.pop                      # workerからの1行目を待つ
worker.join
```

```ruby
# tasks/worker.rb
require "task"

Task::Queue.new(:results).push("hello from core #{Task.core}")
```

プログラムはそれぞれ専用のSpinelランタイムを持ちます。オブジェクト、グローバル変数、ガベージコレクタは共有せず、2つのコアで同時に動きます。あるプログラムで例外や`exit`が起きても、終わるのはそのプログラムだけです。

プログラム間のやりとりには、名前付きの文字列キュー`Task::Queue`を使います。メッセージはコピーされます。文字列以外のデータは、JSONなどの文字列にして送ってください。

`tasks`サンプルでは、片方のコアでLEDを点滅させながら、もう片方で素数を数えます。

```sh
bundle exec rake sim PROJECT=examples/tasks
```

## 注意点

- **1つのプログラムは、起動ごとに1回だけ動かせます。** 同じ名前で2回目の`Task.new`を呼ぶと`ArgumentError`になります。
- **プログラムごとに、スタックのほか約5 KBのメモリを使います。** スタックは、`stack_size:`で変えない限り32 KBです。
- **早めに起動してください。** スタックには連続したメモリが必要です。時間がたつと、空き容量の合計は足りていても、まとまった領域が取れないことがあります。
- **ペリフェラルはファームウェア全体で共有されます。** 2つのプログラムで同じピンやバスを設定すると、互いに干渉します。

すべてのメソッドは[`task`パッケージ](../../packages/task/)にあります。
