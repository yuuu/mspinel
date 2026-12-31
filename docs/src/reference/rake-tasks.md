---
layout: doc
title: Rake tasks
description: What bundle exec rake runs, and the variables it takes.
---

| Task | What it does |
|---|---|
| `rake image` | builds the development image of the board's SDK |
| `rake build` | builds the firmware into `build/<board>/` |
| `rake sim[seconds]` | builds it and runs it on the emulated chip, 15 seconds by default |
| `rake flash` | builds it and writes it to the board |
| `rake monitor` | shows the board's console |
| `rake size` | shows how much memory the firmware takes |
| `rake c` | prints the C that Spinel generates |
| `rake addr2line` | names the code at `ADDRS`, a panic's for example |
| `rake test` | runs the [tests](../tests/) |
| `rake format`, `rake lint` | format the C and the Ruby, or check it |
| `rake clean` | removes the build directories |

`bundle exec rake -T` lists the rest.

## Variables

| Variable | What it sets |
|---|---|
| `BOARD` | the board: `pico2` (the default), `pico2_w` or `xiao_esp32s3` |
| `PROJECT` | the directory whose `main.rb` is built |
| `PORT` | the board's serial port, when it is not found |
| `DRIVE` | a Pico's BOOTSEL drive, when it is not found |
| `SIM_ARGS` | arguments for rp2350sim |
| `SPINEL_CHECKOUT` | where Spinel is, `../spinel` without it |

`SIM_ARGS` can put a device on a bus of the emulated RP2350:

```sh
bundle exec rake sim SIM_ARGS="-i2c-preset 0:bme280@0x76"
```
