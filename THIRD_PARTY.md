# Third-party software

mspinel itself is under the MIT License (`LICENSE`). A firmware built with
it contains parts of the software below, and whoever distributes one takes
on their notice requirements. The paths are in the development images,
and in the release images built on them.

| Software | License | Where its terms are |
|---|---|---|
| [Pico SDK](https://github.com/raspberrypi/pico-sdk) | BSD-3-Clause | `/opt/pico-sdk/LICENSE.TXT` |
| [FreeRTOS](https://github.com/FreeRTOS/FreeRTOS-Kernel) | MIT | `/opt/FreeRTOS-Kernel/LICENSE.md` |
| [lwIP](https://savannah.nongnu.org/projects/lwip/), when a program uses sockets | BSD-3-Clause | `/opt/pico-sdk/lib/lwip/COPYING` |
| [TinyUSB](https://github.com/hathach/tinyusb) (the USB console) | MIT | `/opt/pico-sdk/lib/tinyusb/LICENSE` |
| [cyw43-driver](https://github.com/georgerobotics/cyw43-driver) and the Wi-Fi chip's firmware (Pico 2 W) | Raspberry Pi's grant: only on the RP2040 and other chips of Raspberry Pi's | `/opt/pico-sdk/lib/cyw43-driver/LICENSE.RP` |
| [picolibc](https://github.com/picolibc/picolibc) | BSD and similar | `/usr/share/doc/picolibc-arm-none-eabi/copyright` |
| [ESP-IDF](https://github.com/espressif/esp-idf) with its components (FreeRTOS, lwIP, Mbed TLS, picolibc and others), in place of the above on an ESP32 | Apache-2.0; its components under their own | `/opt/esp/idf/LICENSE`, and `/opt/esp/idf/components/`, in the ESP32s' image |
| [Spinel](https://github.com/matz/spinel), the runtime | MIT | `/opt/spinel/LICENSE` |

`packages/pulse_counter/ports/pico-sdk/pulse_counter.c` carries the quadrature encoder
program of [pico-examples](https://github.com/raspberrypi/pico-examples),
under BSD-3-Clause:

```
Copyright (c) 2023 Raspberry Pi (Trading) Ltd.

Redistribution and use in source and binary forms, with or without modification, are permitted provided that the
following conditions are met:

1. Redistributions of source code must retain the above copyright notice, this list of conditions and the following
   disclaimer.

2. Redistributions in binary form must reproduce the above copyright notice, this list of conditions and the following
   disclaimer in the documentation and/or other materials provided with the distribution.

3. Neither the name of the copyright holder nor the names of its contributors may be used to endorse or promote products
   derived from this software without specific prior written permission.

THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS "AS IS" AND ANY EXPRESS OR IMPLIED WARRANTIES,
INCLUDING, BUT NOT LIMITED TO, THE IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE ARE
DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT HOLDER OR CONTRIBUTORS BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL,
SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR
SERVICES; LOSS OF USE, DATA, OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY,
WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE OF
THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
```

Much of mspinel comes from [espinel](https://github.com/yuuu/espinel)
(MIT). Several packages follow the interfaces of
[PicoRuby](https://github.com/picoruby/picoruby)'s gems (MIT) and the
[mruby / mruby/c peripheral interface guide](https://github.com/mruby/microcontroller-peripheral-interface-guide);
their code is mspinel's own.

The tests run on [rp2350sim](https://github.com/akhenakh/rp2350sim), which is
in the development image and in no firmware.
