---
layout: home
title: Ruby, compiled for the RP2350 and the ESP32-S3
home:
  title: "Ruby, compiled for\nmicrocontrollers"
  tagline: mspinel compiles your Ruby to native code with Spinel and builds it into firmware. Change the microcontroller, and the same code still runs.
  action: Build your first firmware
  same:
    title: Another microcontroller, the same code
    text: This program blinks the board’s LED. Each board wires its LED differently, yet the program does not change. Only <code>BOARD=</code> does, when you build.
    led:
      wifi: On this board the LED hangs on the Wi-Fi chip.
      high: On this board the LED is on GPIO%{pin} and lights when it is high.
      low: On this board the LED is on GPIO%{pin} and lights when it is low.
  path:
    title: From Ruby to firmware, through Spinel
    steps:
      - name: main.rb
        text: The Ruby you write.
      - name: Spinel
        text: Compiles the whole program to C, ahead of time.
      - name: sdk
        text: The chip maker’s own SDK builds the C into native code.
      - name: Firmware
        text: Runs on the chip as it is. There is no interpreter.
  packages: Packages, by what they drive
  status:
    title: An early prototype, tested mostly on emulators
    text: Anything may change. This is what has been run so far.
    chips:
      - name: RP2350
        text: Raspberry Pi Pico 2 and Pico 2 W, on the Pico SDK, FreeRTOS and lwIP. Tested on rp2350sim. On a Pico 2 W, the LED, the console and the access point have run. A Pico 2 has not been tried.
      - name: ESP32-S3
        text: Seeed Studio XIAO ESP32S3, on ESP-IDF. Tested on QEMU. The LED and the console have run on a board, and more did in an earlier version. TLS and cryptography are here only.
---
