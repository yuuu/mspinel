# mspinel (the command)

Builds Ruby programs for microcontrollers with
[mspinel](https://github.com/yuuu/mspinel): Ruby compiled ahead of time by
Spinel, on the chip maker's own SDK. The compiler and the SDK come in a
Docker image, pulled on first use; writing the firmware to a board and its
console run on this host, over USB.

Requires Docker and Ruby 3.2 or later.

```sh
gem install mspinel
mspinel new hello            # a main.rb, or --example NAME (mspinel examples)
cd hello
mspinel sim                  # build it and run it on the emulated chip
mspinel flash monitor        # build it, write it to the attached board, show its console
```

| Board | Chip | Image | Download, on disk |
|---|---|---|---|
| `pico2` (the default), `pico2_w` | RP2350 | `ghcr.io/yuuu/mspinel:<version>-pico-sdk` | 1.4 GB, 6.5 GB |
| `xiao_esp32s3` | ESP32-S3 | `ghcr.io/yuuu/mspinel:<version>-esp-idf` | 4.2 GB, 13.5 GB |

`<version>` is the gem's.

## A project

A directory with a `main.rb`. Beside it:

- other `.rb` files, pulled in with `require_relative`
- `tasks/<name>.rb`, programs of their own started with `Task.new(:name)`
- `spin.toml`, whose `[dependencies]` add packages of your own,
  `name = { path = "../my_package" }`
- `.mspinel-board`, the name of the board it is for, which `mspinel new
  --board NAME` writes. `--board NAME` on any command builds for another one
  that once.
- `sdkconfig.defaults`, ESP-IDF settings over mspinel's, for an ESP32 (a
  change takes effect after `mspinel clean`)

mspinel's own packages (`gpio`, `led`, `i2c`, `spi`, `uart`, `pwm`,
`network`, `net/mqtt`, ...) are found with `require`, and `require "board"`
gives the board's pins; see mspinel's README for what each provides.

A build keeps `build/<board>/` and a compiler cache (`.ccache/`) in the
project; `mspinel new` lists them in `.gitignore`.

## Commands

| Command | |
|---|---|
| `mspinel new DIR [--board NAME] [--example NAME]` | create a project |
| `mspinel examples`, `mspinel boards` | list the examples, the boards |
| `mspinel build` | build the firmware into `build/<board>/` |
| `mspinel sim [SECONDS] [-- ARG...]` | build it and run it on the emulated chip, 15 seconds by default: rp2350sim, which takes the `ARG`s (`-- -i2c-preset 0:bme280@0x76`), or ESP-IDF's QEMU |
| `mspinel flash [monitor] [--port P] [--drive DIR] [--baud B]` | build it and write it to the board |
| `mspinel monitor [--port P] [--no-reset]` | show the board's console (Ctrl-] quits) |
| `mspinel size` | the firmware's memory usage |
| `mspinel c [TASK]` | the C Spinel generates for `main.rb` (or `tasks/TASK.rb`) |
| `mspinel addr2line ADDR...` | name the code at addresses, a panic's say |
| `mspinel menuconfig` | change ESP-IDF's settings, until `mspinel clean` |
| `mspinel clean` | remove what was built, for every board |
| `mspinel shell` | a shell in the image, the project at `/project` |
| `mspinel version` | the gem's version, and those in the images that are here |

`-C DIR`, before the command, runs it in another directory. A new RP2350
board is flashed with its BOOTSEL button held while it is plugged in; `--drive`
names the drive it shows up as where it is not found.
`MSPINEL_RELEASE_PICO_IMAGE` and `MSPINEL_RELEASE_ESP_IMAGE` name other
images.

## License

MIT. The images also carry the Pico SDK or ESP-IDF, Spinel and other
software under their own licenses; see mspinel's `THIRD_PARTY.md`.
