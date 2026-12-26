# Every board says the same things about itself, and its LED works.
require "board"
require "led"

puts "it has a name: #{!Board::NAME.empty? && !Board::CHIP.empty?}"
pins = [Board::I2C_SDA, Board::I2C_SCL, Board::SPI_SCK, Board::SPI_COPI, Board::SPI_CIPO, Board::SPI_CS,
        Board::UART_TXD, Board::UART_RXD, Board::PIN_A, Board::PIN_B]
puts "pins: #{pins.all? { |pin| pin >= 0 }}, side by side: #{(Board::PIN_A - Board::PIN_B).abs == 1}"
puts "a UART besides the console's: #{Board::UART_UNIT > 0}"
p [LED.on?, LED.on, LED.toggle, LED.toggle, LED.off, LED.on?]
