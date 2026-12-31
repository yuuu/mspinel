---
layout: doc
title: memory
description: ヒープ、スタック、ガベージコレクタの状態を数値で確認します。
---

```ruby
require "memory"

puts Memory.report
```

```
heap  [######--------------]  92.3K / 440.0K used, 347.7K free (largest block 340.1K, least free 330.2K)
stack [##------------------]   2.4K /  32.0K used, peak 7.1K, SystemStackError at 26.0K
gc    40.1K counted, next collection at 72.0K, 12 collections (2 full)
```

| メソッド | 説明 |
|---|---|
| `Memory.report` | 上の3行を返します |
| `Memory.summary` | 同じ内容を1行にまとめます。ループでの表示向けです |
| `Memory.heap(region = :all)` | `:total`、`:used`、`:free`、`:largest_free_block`、`:minimum_free` |
| `Memory.stack` | `:size`、`:used`、`:peak`、`:limit`、`:free` |
| `Memory.gc` | `:bytes`、`:threshold`、`:count`、`:full_count` |

下の3つはハッシュを返します。サイズの単位はバイトです。`region`には`:all`、`:internal`、`:spiram`（PSRAM）を指定できます。
