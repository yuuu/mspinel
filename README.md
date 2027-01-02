# mspinel

Ruby programs compiled ahead of time by
[Spinel](https://github.com/matz/spinel), as firmware for microcontrollers.
One set of packages runs on every chip, over the chip maker's own SDK.
There is no interpreter on the chip, and it is not based on mruby.

| Chip | Boards (`BOARD=`) | On |
|---|---|---|
| RP2350 | Raspberry Pi Pico 2 (`pico2`, the default), Pico 2 W (`pico2_w`) | Pico SDK, FreeRTOS, lwIP |
| ESP32-S3 | Seeed Studio XIAO ESP32S3 (`xiao_esp32s3`) | ESP-IDF |

```ruby
require "led"

loop do
  LED.toggle
  sleep 0.5
end
```

## Status

An early prototype: anything may change. The packages are tested on the host
and, as far as the emulators model the hardware, on emulated chips: an
RP2350 on [rp2350sim](https://github.com/akhenakh/rp2350sim) and an
ESP32-S3 on ESP-IDF's QEMU. On boards:

- **RP2350: a first run on a Pico 2 W**: the LED (which hangs on the Wi-Fi
  chip), the console over USB, the restart into BOOTSEL mode over USB, the
  board as a Wi-Fi access point, which a device joined, and `mspinel flash`
  and `mspinel monitor` from a Mac, with `examples/hello` and
  `examples/blink`. Nothing else has been tried on a board, and nothing at
  all on a Pico 2. Of that, no test covers what the emulator does not
  model: joining a Wi-Fi network, traffic over Wi-Fi, writing with
  picotool, and the erratum E9 (see [RP2350](#rp2350)).
- **ESP32-S3: the current version has run on a XIAO ESP32S3**: the LED, the
  console over USB, and `mspinel flash` and `mspinel monitor` from a Mac,
  with `examples/hello` and `examples/blink`. An earlier version, before
  Spinel was last updated, also ran GPIO, PWM, UART, SPI, the pulse counter,
  the board as a Wi-Fi access point and TCP over it, and cryptography.
  Joining a Wi-Fi network, TLS on a board, and I2C with a device on the bus
  have not been tried.

`mbedtls`, `ssl_socket` and MQTT over TLS are there on the ESP32-S3 only.

## Getting started

The `mspinel` command builds a project of your own (a directory with a
`main.rb`) in a Docker image that carries the chip's SDK, Spinel and mspinel
itself, and flashes the board from the host. It needs Docker and Ruby 3.2 or
later, and no checkout of this repository or of Spinel.
The gem and the images are not published yet; until they are, see
[Releasing](#releasing) for how to build both here.

```sh
gem install mspinel
mspinel new hello --example hello   # --board xiao_esp32s3 for an ESP32-S3
cd hello
mspinel sim                         # build and run it on the emulated chip
mspinel flash monitor               # or on a board attached over USB
```

[`cli/README.md`](cli/README.md) describes the command. The rest of this
README is about working on mspinel itself, in this repository; the
examples, packages, path dependencies and tasks it describes, and what it
says of [flashing](#flashing), apply to a project of your own too.

## Requirements

- Docker
- Ruby (see `.ruby-version`) and Bundler, for the Rake tasks
- A checkout of Spinel next to this directory (`../spinel`), with the commit
  `.spinel-version` names. Set `SPINEL_CHECKOUT` to use another location.

## Usage

```sh
bundle install
bundle exec rake image    # build the development image
bundle exec rake build    # build the firmware
bundle exec rake sim      # build and run it on the emulated chip
bundle exec rake flash    # build and write it to a board over USB
bundle exec rake monitor  # show the board's console
bundle exec rake test     # run the host tests, then the emulator's
```

- `BOARD=<name>` picks the board for every task, `pico2` without it;
  `boards/` says how to add one. Each has a build directory,
  `build/<board>/`, and each SDK a development image: for the ESP32-S3, run
  `rake image BOARD=xiao_esp32s3` too.
- `require "board"` gives a program the board's pins (`Board::I2C_SDA` and
  so on), so one program runs on every board.
- `PROJECT=<dir>` builds `<dir>/main.rb` in place of `lib/main.rb`. The
  directory can be anywhere; other files are pulled in with
  `require_relative`.
- `rake sim` runs 15 seconds; `rake sim[30]` longer. `SIM_ARGS` goes to
  rp2350sim, to put a device on a bus, say:
  `SIM_ARGS="-i2c-preset 0:bme280@0x76"`.

`rake -T` lists the rest.

### Flashing

`rake flash` and `rake monitor` run on the host, and find the board's serial
port, or take `PORT=<device>`. In the monitor, Ctrl-] quits.

**RP2350.** The first time, hold the board's BOOTSEL button while plugging it
in; it shows up as a drive, `RP2350`, and the firmware is copied to it.
After that, a board running mspinel restarts into that mode by itself. Where
the drive is not mounted automatically, name it with `DRIVE=<dir>` or
install `picotool`, which is then used.

Ctrl-T Ctrl-B in the monitor restarts the board into BOOTSEL mode. The
console is on USB and on UART0 (GPIO0 and 1, 115200 baud) at once. A board
plugged into a computer waits up to 3 seconds for a terminal before it
starts the program, so `rake flash monitor` misses nothing.

**ESP32-S3.** The [esp_flash](https://github.com/yuuu/esp_flash) gem writes
the firmware over USB, and the monitor restarts the board as it starts.

## Examples

| Example | |
|---|---|
| `blink` | blinks the board's own LED |
| `hello` | plain Ruby and `Memory.report` |
| `tasks` | two programs at once, one on each core: one blinks, the other counts primes and reports through a queue |
| `encoder` | counts a quadrature encoder on the board's `PIN_A` and `PIN_B` |
| `oled` | an animation on a 128x64 SSD1306 OLED on the board's I2C pins |
| `lidar` | a radar of what a YDLIDAR X2 on the board's UART sees, on that OLED |
| `wifi_ap` | makes the board an access point that echoes UDP |
| `wifi_http` | joins Wi-Fi, fetches a page and serves one that switches the LED |
| `mqtt` | publishes to an MQTT broker, and switches the LED on its messages |
| `wifi_https` | fetches a page over TLS (ESP32-S3) |
| `aws_iot` | talks to AWS IoT Core over MQTT with TLS and the thing's certificate (ESP32-S3) |

```sh
bundle exec rake flash monitor PROJECT=examples/blink
```

`wifi_http`, `mqtt`, `wifi_https` and `aws_iot` read a `config.rb` (ignored
by git); copy their `config.example.rb` first. The Wi-Fi ones need a board with
it: `BOARD=pico2_w` or `xiao_esp32s3`.

## Packages

| Package | |
|---|---|
| `gpio` | `GPIO.new(pin, GPIO::OUT)` (or `IN`, `IN_OUT`), with `GPIO::PULL_UP` or `PULL_DOWN` as a third argument; `high`, `low`, `write(0 or 1)`, `read`, `high?` |
| `led` | the board's own LED: `LED.on`, `off`, `toggle`, `write(bool)`, `on?` |
| `machine` | `Machine.sleep(seconds)`, `Machine.reset`, `Machine.unique_id` |
| `i2c` | `I2C.new(scl_pin:, sda_pin:, frequency: 100_000)`; `write(addr, *outputs)`, `read(addr, bytes, *outputs)`, `scan` |
| `spi` | `SPI.new(sck_pin:, copi_pin:, cipo_pin:, cs_pin:, frequency: 1_000_000, mode: 0, first_bit: SPI::MSB_FIRST)`; `write`, `read`, `transfer(outputs, additional_read_bytes = 0)`, `setmode` |
| `uart` | `UART.new(unit, baudrate: 9600, txd_pin:, rxd_pin:)`; `write`, `puts`, `read`, `gets`, `bytes_available`, `can_read_line`, `flush`, `clear_rx_buffer`, `send_break`, `setmode` |
| `pwm` | `PWM.new(pin, frequency:, duty: 50)`; `frequency(hz)`, `period_us`, `duty(percent)`, `pulse_width_us` |
| `pulse_counter` | `PulseCounter.new(pin_a, pin_b, glitch_ns: 1000, pull_up: true)`, a quadrature encoder at x4, which counts up while A leads B; `count`, `clear` |
| `preferences` | `Preferences.new(namespace)`: small Strings kept in the flash; `store[key]`, `store[key] = value`, `delete` |
| `memory` | `Memory.heap`, `Memory.stack`, `Memory.gc`; `Memory.report` prints them |
| `task` | `Task.new(:name)` starts `tasks/<name>.rb`; `Task::Queue` (see Tasks) |
| `network` | `Network::WiFi` (`init(country)`, `connect_timeout(ssid, password, auth, seconds)`, `ipv4_address`, ...) and `Network::WiFi::AccessPoint` (`start(ssid, password, channel:, max_connections:)`, `stop`, `station_count`, ...); `Network::Ethernet`, the one QEMU gives an ESP32-S3 |
| `net/mqtt` | an MQTT 3.1.1 client, `Net::MQTT::Client`, with QoS 0 and 1 |
| `ssl_socket` | TLS clients, `SSLSocket.open(host, port, SSLContext.new)`, on the ESP32-S3 (see Networking) |
| `mbedtls` | `MbedTLS::Digest`, `HMAC`, `CMAC`, `Cipher` (AES-CBC and GCM), `PKey::RSA` and `PKey::EC`, on the ESP32-S3 |

The peripheral packages follow the
[peripheral interface guide](https://github.com/mruby/microcontroller-peripheral-interface-guide)
of mruby and mruby/c; `network`, `net/mqtt` and `pulse_counter`
[PicoRuby](https://github.com/picoruby/picoruby)'s interfaces. A setting the
chip refuses raises `ArgumentError`, a transfer that fails `IOError`.

### What differs between the chips

The ESP32-S3 takes any pin for any peripheral. SPI is unit 2 there unless
`unit:` says 3.

#### RP2350

- **Pins belong to units.** The chip wires each peripheral to a few pins.
  `i2c` and `spi` tell the unit from the pins, so leave it out. A pin that
  does not fit raises `ArgumentError`.

  | | Unit 0 | Unit 1 |
  |---|---|---|
  | I2C SDA, SCL | GPIO0/1, 4/5, 8/9, 12/13, 16/17, 20/21, ... | GPIO2/3, 6/7, 10/11, 14/15, 18/19, 26/27 |
  | SPI CIPO, SCK, COPI | GPIO0/2/3, 4/6/7, 16/18/19, 20/22/23 | GPIO8/10/11, 12/14/15, 24/26/27 |
  | UART TXD, RXD | GPIO0/1 (the console), 12/13, 16/17 | GPIO4/5, 8/9, 20/21, 24/25 |

- **PWM:** GPIO0 and 1 share a frequency, as do 2 and 3 and so on; of two
  pins 16 apart only one can be a PWM.
- **PulseCounter:** the two pins must be side by side.
- **Preferences:** a write stops both cores while the flash is written
  (about 50 ms when a sector is erased).
- **Pull-downs:** on early RP2350s an input that floats can hold itself
  high against the internal pull-down (erratum E9). `gpio` works around it
  for a pin that is an input only; an external pull-down of 8.2 kΩ or less
  always works.

### Path dependencies

A project can use packages kept elsewhere. Declare them by path in a
`spin.toml` beside its `main.rb`:

```toml
[dependencies]
rover = { path = "../packages/rover" }
```

`require "rover"` then finds `../packages/rover/rover.rb`, and the
package's `.c` files are built into the firmware. Git and index
dependencies are refused. `test/path_deps/app` is an example.

### Tasks

Every `tasks/<name>.rb` beside the entry point is a program of its own,
with its own copy of Spinel's runtime, that `Task.new(:name)` starts on a
FreeRTOS task. The programs share no object and run on both cores at once;
they talk through named queues of Strings.

```ruby
# main.rb
require "task"

results = Task::Queue.new(:results)
worker = Task.new(:worker, core: 1)   # tasks/worker.rb
puts results.pop
worker.join

# tasks/worker.rb
require "task"

Task::Queue.new(:results).push("hello from core #{Task.core}")
```

A program runs once a boot, and costs its stack (32 KB unless `stack_size:`
says otherwise) and about 5 KB more. Start them early, while the heap has a
block that large.

### Networking

Sockets are Spinel's own `require "socket"` (`TCPSocket`, `TCPServer`,
`UDPSocket`), over IPv4.

```ruby
require "network"
require "socket"

Network::WiFi.init("JP")
Network::WiFi.connect_timeout("my-ssid", "my-password", Network::WiFi::Auth::WPA2_AES_PSK, 30) or abort "refused"
s = TCPSocket.new("example.com", 80)
```

On the ESP32-S3, `require "ssl_socket"` adds TLS 1.2. The server is checked
against ESP-IDF's bundle of root certificates, or the ones given to
`SSLContext#set_ca_pem`; dates are not checked. Close a socket when done: a
session takes about 20 KB. MQTT goes over TLS with `ssl_context:`, in a
program that requires `ssl_socket` too. On the RP2350 a program that uses
either package does not build, and the build names it.

### Limits

- Integers are 32-bit, `Thread` and `Fiber` are not there, and there are no
  files.
- About 390 KB of RAM is free for programs on a Pico 2, and about 320 KB on
  an ESP32-S3 without PSRAM, less with Wi-Fi on.

## Tests

```sh
bundle exec rake test:host                            # TESTS='spi heap' for some
bundle exec rake test:sim                             # TESTS='test/sim/gpio.rb' for some
bundle exec rake test:sim TESTS=test/sim/new.rb REGEN=1  # write its snapshot
```

`test:host` runs the packages' Ruby with their C replaced by stubs
(`test/host/`), and C that does not need the chip (`test/host/c/`: the heap,
the flash log behind `Preferences` under simulated power cuts, the DHCP
server) with the address and undefined behaviour sanitizers.

`test:sim` runs each program as a firmware on the emulated chip and compares
its output with `<name>.expected`: those in `test/conformance/`, which every
chip must pass, and those of `BOARD`'s own chip, in `test/sim/` (RP2350) or
`test/esp-idf/` (ESP32-S3). A line
`# sim: <arguments>` in a program puts devices on its buses; for QEMU,
`# beside: <script>` runs a Ruby program next to it, such as the TLS server
of `test/esp-idf/tls`.

`test:cli` runs the tests of the `mspinel` command, on the host and with a
stand-in for Docker.

## Releasing

A tag `v<version>` (the gem's, `cli/lib/mspinel/version.rb`) publishes, once
every CI job has passed, the release images to GHCR and then the gem to
RubyGems (the `publish-image`, `publish-manifest` and `publish-gem` jobs):

- `ghcr.io/yuuu/mspinel:<version>-pico-sdk` and `<version>-esp-idf`
  (`docker/release.Dockerfile`): each a development image with mspinel at
  `/opt/mspinel`, for amd64 and arm64 under the one name.
- `mspinel`, the gem in `cli/`, which builds with the images of its own
  version.

Before the first release, RubyGems needs a pending trusted publisher for
`mspinel` (this repository, the workflow `ci.yml`, the environment
`release`), GitHub that environment, and after it the GHCR package has to be
made public.

To try the command on this checkout, build the images on the development
ones. They get the names the gem looks for, so nothing is pulled;
`MSPINEL_RELEASE_PICO_IMAGE` and `MSPINEL_RELEASE_ESP_IMAGE` name others, for
the task and the command alike.

```sh
bundle exec rake release:image                      # and BOARD=xiao_esp32s3
ruby cli/exe/mspinel new /tmp/hello
ruby cli/exe/mspinel -C /tmp/hello sim
```

## License

MIT (`LICENSE`). A firmware also contains software under other licenses;
see `THIRD_PARTY.md`, in particular for the Wi-Fi driver of a Pico 2 W.
