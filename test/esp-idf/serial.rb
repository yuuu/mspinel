# The spi and uart packages on an ESP32-S3: the units and what the port
# refuses. QEMU has no SPI2 or SPI3 (a transfer would never end) and nothing
# is on UART1, so no byte comes back here.
require "spi"
require "uart"

puts "SPI's default unit: #{SPI.new(sck_pin: 7, copi_pin: 9, cipo_pin: 8).unit}"
spi = SPI.new(3, sck_pin: 7, copi_pin: 9, cs_pin: 4, mode: 3)
puts "the other: #{spi.unit}"
spi.setmode(frequency: 8_000_000, first_bit: SPI::LSB_FIRST)

uart = UART.new(1, baudrate: 115_200, txd_pin: 43, rxd_pin: 44)
puts "wrote #{uart.write("hello")}"
uart.flush
uart.send_break
uart.setmode(baudrate: 9600, parity: UART::EVEN, stop_bits: 2)
puts "waiting: #{uart.bytes_available}, a line: #{uart.can_read_line}"

[-> { SPI.new(0, sck_pin: 7) },
 -> { SPI.new(4, sck_pin: 7) },
 -> { SPI.new(sck_pin: 99) },
 -> { SPI.new(sck_pin: 7, mode: 4) },
 -> { spi.setmode(frequency: 0) },
 -> { UART.new(3) },
 -> { UART.new(1, txd_pin: 99) },
 -> { UART.new(1, data_bits: 9) }].each do |f|
  f.call
  puts "no error"
rescue ArgumentError => e
  puts "ArgumentError: #{e.message}"
end
