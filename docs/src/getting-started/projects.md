---
layout: doc
title: Projects
description: The files of a program, and packages kept outside it.
---

A project is a directory with a `main.rb`. It can be anywhere:

```sh
bundle exec rake flash monitor PROJECT=../rover
```

Without `PROJECT`, the tasks build `lib/main.rb` of mspinel itself.

```
rover/
├── main.rb         # the program
├── sensor.rb       # require_relative "sensor"
├── tasks/
│   └── worker.rb   # another program, started with Task.new(:worker)
└── spin.toml       # packages of your own, by path
```

Only `main.rb` is required. Spinel resolves `require` and `require_relative`
when it compiles, so every file a program uses ends up in the firmware. The
programs in `tasks/` are explained in [Tasks](../../guides/tasks/).

## Packages of your own

A project can use packages kept elsewhere. Declare them by path in a
`spin.toml` beside `main.rb`:

```toml
[dependencies]
motor = { path = "../packages/motor" }
```

`require "motor"` then finds `../packages/motor/motor.rb`, and the package's
`.c` files are built into the firmware. Git and index dependencies are
refused. `test/path_deps/app` in the repository is a working example.

## Look at the generated C

```sh
bundle exec rake c PROJECT=../rover               # main.rb
bundle exec rake c PROJECT=../rover TASK=worker   # tasks/worker.rb
```
