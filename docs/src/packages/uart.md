---
layout: doc
title: uart
description: Serial ports, written and read as Strings.
pins: [UART_TXD, UART_RXD]
---

```ruby
require "board"
require "uart"

uart = UART.new(Board::UART_UNIT, baudrate: 115_200,
                txd_pin: Board::UART_TXD, rxd_pin: Board::UART_RXD)
uart.puts "hello"
line = uart.gets  # waits for a line, "\n" included
```

## `UART.new(unit, baudrate: 9600, txd_pin:, rxd_pin:)`

It also takes `data_bits:`, `stop_bits:`, `parity:` (`UART::EVEN` or
`UART::ODD`) and `flow_control: UART::RTSCTS` with `rts_pin:` and `cts_pin:`.

| Method | What it does |
|---|---|
| `write(string)`, `puts(string)` | send |
| `read(bytes)`, `gets` | wait until that much, or a line, has come |
| `bytes_available`, `can_read_line` | what has come so far |
| `flush` | waits until everything has gone out |
| `clear_rx_buffer` | drops what has come in |
| `send_break(seconds)` | holds the line low |
| `setmode(...)` | changes the settings given |

Unit 0 is the console. `UART.new(0)` applies its settings to the console, the
default of 9600 baud among them.
