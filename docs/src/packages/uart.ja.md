---
layout: doc
title: uart
description: シリアルポートを文字列で読み書きします。
pins: [UART_TXD, UART_RXD]
---

```ruby
require "board"
require "uart"

uart = UART.new(Board::UART_UNIT, baudrate: 115_200,
                txd_pin: Board::UART_TXD, rxd_pin: Board::UART_RXD)
uart.puts "hello"
line = uart.gets  # 1行届くまで待つ（改行を含む）
```

## `UART.new(unit, baudrate: 9600, txd_pin:, rxd_pin:)`

ほかに`data_bits:`、`stop_bits:`、`parity:`（`UART::EVEN`か`UART::ODD`）を指定できます。フロー制御を使うときは、`flow_control: UART::RTSCTS`と`rts_pin:`、`cts_pin:`を渡します。

| メソッド | 説明 |
|---|---|
| `write(string)`、`puts(string)` | 送信します |
| `read(bytes)`、`gets` | 指定したバイト数、または1行が届くまで待って返します |
| `bytes_available`、`can_read_line` | 届いているバイト数と、1行読めるかどうかを返します |
| `flush` | すべて送り終わるまで待ちます |
| `clear_rx_buffer` | 受信済みのデータを捨てます |
| `send_break(seconds)` | ブレーク信号を送ります |
| `setmode(...)` | 渡した設定だけを変えます |

ユニット0はコンソールです。`UART.new(0)`とすると、デフォルトの9600 baudを含めて、設定がコンソールに反映されます。
