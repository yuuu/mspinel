---
layout: doc
title: Quick start
description: Build a Ruby program, run it on the emulated chip, then write it to a board.
---

## Requirements

- Docker
- Ruby (the version in `.ruby-version`) and Bundler, for the Rake tasks
- A checkout of Spinel next to mspinel's, with the commit that
  `.spinel-version` names

```sh
git clone https://github.com/matz/spinel
git clone https://github.com/yuuu/mspinel
git -C spinel checkout "$(cat mspinel/.spinel-version)"
cd mspinel
bundle install
```

If Spinel is somewhere else, set `SPINEL_CHECKOUT` to its path.

## Build the development image

```sh
bundle exec rake image
```

The image holds the SDK, the compilers, the emulator and Spinel. Each SDK has
its own image. For the ESP32-S3, build the other one too:

```sh
bundle exec rake image BOARD=xiao_esp32s3
```

## Run it without a board

```sh
bundle exec rake sim PROJECT=examples/hello
```

This builds `examples/hello/main.rb` and runs it on an emulated RP2350 for 15
seconds. `rake sim[30]` runs it longer.

## Run it on a board

```sh
bundle exec rake flash monitor PROJECT=examples/blink
```

This builds the firmware, writes it to the board over USB and shows its
console. The first time, a Pico needs its BOOTSEL button held while you plug
it in. See [Flashing a board](../flashing/).

Every task takes `BOARD=pico2` (the default), `BOARD=pico2_w` or
`BOARD=xiao_esp32s3`.

## Next steps

- [Projects](../projects/): put your program in a directory of its own.
- [Boards and pins](../../guides/boards/): what is where, and what differs
  between the chips.
- [Examples](../../reference/examples/): programs ready to run.
