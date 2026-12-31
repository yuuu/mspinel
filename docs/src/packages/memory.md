---
layout: doc
title: memory
description: The heap, the stack and the garbage collector, as numbers.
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

| Method | What it does |
|---|---|
| `Memory.report` | the three lines above |
| `Memory.summary` | the same in one line, for a loop |
| `Memory.heap(region = :all)` | `:total`, `:used`, `:free`, `:largest_free_block` and `:minimum_free` |
| `Memory.stack` | `:size`, `:used`, `:peak`, `:limit` and `:free` |
| `Memory.gc` | `:bytes`, `:threshold`, `:count` and `:full_count` |

The last three answer Hashes, sizes in bytes. A region is `:all`, `:internal`
or `:spiram` (PSRAM).
