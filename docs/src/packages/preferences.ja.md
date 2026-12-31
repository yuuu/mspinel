---
layout: doc
title: preferences
description: 小さな文字列をフラッシュに保存します。リセットや電源断のあとも残ります。
---

```ruby
require "preferences"

store = Preferences.new("app")
boots = (store["boots"] || "0").to_i + 1
store["boots"] = boots.to_s
puts "boot #{boots}"
```

| メソッド | 説明 |
|---|---|
| `store[key]` | 値を返します。なければ`nil`です |
| `store[key] = value` | 値を保存します。処理が戻った時点で、フラッシュへの書き込みは終わっています |
| `store.delete(key)` | 値を削除します |

名前空間とキーは最大15バイト、値は最大1023バイトです。書き込み中に電源が切れても、古い値か新しい値のどちらかが残ります。

RP2350では、フラッシュに書き込む間、両方のコアが止まります。セクタの消去を伴うときは約50ミリ秒かかります。新しいファームウェアを書き込んでも、保存した値は残ります。
