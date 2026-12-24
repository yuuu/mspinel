# UART1 with a device on it that answers each line in capitals
# (devices/shout.lua). The emulator prints what a UART sends, so that is in
# the snapshot too.
# sim: -uart-plugin 1=%{dir}/devices/shout.lua
require "uart"

uart = UART.new(1, baudrate: 115200, txd_pin: 4, rxd_pin: 5)
uart.puts "hello"
p uart.gets
uart.write("one\ntwo\n")
p uart.read(4)
p uart.gets
puts "waiting: #{uart.bytes_available}, a line: #{uart.can_read_line}"

# more than the FIFO holds, while the program is not looking
uart.puts "x" * 300
uart.flush
sleep 0.1
puts "waiting: #{uart.bytes_available}, a line: #{uart.can_read_line}"
uart.clear_rx_buffer
puts "waiting: #{uart.bytes_available}"
uart.setmode(baudrate: 9600, parity: UART::EVEN, stop_bits: 2)
uart.send_break
uart.puts "after a break"
p uart.gets.end_with?("AFTER A BREAK\n")
