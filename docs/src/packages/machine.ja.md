---
layout: doc
title: machine
description: ボード固有の番号の取得、待機、再起動ができます。
---

```ruby
require "machine"

puts Machine.unique_id
Machine.sleep(0.5)
```

| メソッド | 説明 |
|---|---|
| `Machine.unique_id` | ボード固有の番号を16進数で返します。RP2350ではシリアル番号、ESP32-S3ではMACアドレスです |
| `Machine.sleep(seconds)` | `sleep`と同じように待ちます。小数も使えます |
| `Machine.reset` | チップを再起動します。呼び出し元には戻りません |
