---
layout: doc
title: Tests
description: How mspinel's own packages are tested, without a board.
---

```sh
bundle exec rake test        # both kinds
bundle exec rake test:host   # on the host
bundle exec rake test:sim    # on the emulated chip
```

## On the host

`test:host` runs the packages' Ruby with their C replaced by stubs
(`test/host/`), and the C that needs no chip (`test/host/c/`) with the address
and undefined behaviour sanitizers. `TESTS='spi heap'` picks some.

## On the emulated chip

`test:sim` runs each program as a firmware and compares its output with
`<name>.expected`.

| Directory | Runs on |
|---|---|
| `test/conformance/` | every chip, with the same results |
| `test/sim/` | the RP2350, on rp2350sim |
| `test/esp-idf/` | the ESP32-S3, on QEMU |

```sh
bundle exec rake test:sim TESTS=test/sim/gpio.rb
bundle exec rake test:sim TESTS=test/sim/new.rb REGEN=1   # write its snapshot
bundle exec rake test:sim BOARD=xiao_esp32s3
```

A line `# sim: <arguments>` in a program puts devices on the RP2350's buses.
For QEMU, `# beside: <script>` runs a Ruby program next to it.
