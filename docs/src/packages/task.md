---
layout: doc
title: task
description: Start other programs, and talk to them through queues.
---

```ruby
require "task"

worker = Task.new(:worker, core: 1)  # tasks/worker.rb
puts worker.value                    # its exit status
```

See the [Tasks guide](../../guides/tasks/) for how programs run side by side.

## `Task.new(:name, core: nil, priority: 5, stack_size: 32 * 1024)`

| Method | What it does |
|---|---|
| `join(timeout = nil)` | waits for the program to end; nil when the time ran out |
| `value` | waits, and answers its exit status |
| `alive?` | whether it still runs |
| `Task.current`, `Task.core` | the running program's name and its core |
| `Task.list` | the name of every program in the firmware |

## `Task::Queue.new(:name, capacity = 8)`

A queue of Strings that every program opens by its name. There can be 8.

| Method | What it does |
|---|---|
| `push(string, timeout: nil)`, `<<` | adds a copy, waiting while the queue is full |
| `pop(timeout: nil)` | takes the first; nil when the time ran out |
| `size`, `empty?` | how many are waiting |
