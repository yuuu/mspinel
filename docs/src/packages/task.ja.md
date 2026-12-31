---
layout: doc
title: task
description: ほかのプログラムを起動し、キューでやりとりします。
---

```ruby
require "task"

worker = Task.new(:worker, core: 1)  # tasks/worker.rb
puts worker.value                    # 終了ステータス
```

プログラムを並行して動かす仕組みは、[タスクのガイド](../../guides/tasks/)で説明しています。

## `Task.new(:name, core: nil, priority: 5, stack_size: 32 * 1024)`

| メソッド | 説明 |
|---|---|
| `join(timeout = nil)` | プログラムの終了を待ちます。時間切れなら`nil`を返します |
| `value` | 終了を待ち、終了ステータスを返します |
| `alive?` | まだ動いていれば`true`を返します |
| `Task.current`、`Task.core` | 実行中のプログラムの名前と、動いているコアを返します |
| `Task.list` | ファームウェアに入っている全プログラムの名前を返します |

## `Task::Queue.new(:name, capacity = 8)`

どのプログラムからも名前で開ける、文字列のキューです。最大8個まで作れます。

| メソッド | 説明 |
|---|---|
| `push(string, timeout: nil)`、`<<` | 文字列のコピーを追加します。いっぱいのときは空くまで待ちます |
| `pop(timeout: nil)` | 先頭を取り出します。時間切れなら`nil`を返します |
| `size`、`empty?` | 待っているメッセージの数と、空かどうかを返します |
