---
layout: doc
title: Tasks
description: Run several Ruby programs at once, on both cores.
---

Every `tasks/<name>.rb` beside `main.rb` is built into the firmware as a
program of its own. `Task.new(:name)` starts it on a FreeRTOS task.

```ruby
# main.rb
require "task"

results = Task::Queue.new(:results)
worker = Task.new(:worker, core: 1)   # tasks/worker.rb
puts results.pop                      # waits for the worker's first line
worker.join
```

```ruby
# tasks/worker.rb
require "task"

Task::Queue.new(:results).push("hello from core #{Task.core}")
```

Each program has its own copy of Spinel's runtime. Programs share no objects,
no globals and no garbage collector, and run on both cores at once. An
exception or `exit` in one ends that program only.

They talk through `Task::Queue`, named queues of Strings. A message is a
copy, so send anything else as text, JSON for example.

The `tasks` example blinks the LED on one core while the other counts primes:

```sh
bundle exec rake sim PROJECT=examples/tasks
```

## Things to keep in mind

- **A program runs once per boot.** A second `Task.new` with the same name
  raises `ArgumentError`.
- **Each program costs its stack and about 5 KB more.** The stack is 32 KB
  unless `stack_size:` says otherwise.
- **Start programs early.** A stack is one block of the heap. Later on, the
  heap may have enough room in total but no single block that large.
- **Peripherals belong to the whole firmware.** Two programs that set up the
  same pin or bus get in each other's way.

See the [`task` package](../../packages/task/) for every method.
