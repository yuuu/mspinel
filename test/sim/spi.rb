# A W25Q16 flash chip on SPI0, by the emulator's model of it.
# The model answers the id command from its first byte on, one early.
# sim: -spi-preset 0:w25q16@17
require "spi"

flash = SPI.new(sck_pin: 18, copi_pin: 19, cipo_pin: 16, cs_pin: 17, frequency: 10_000_000)
puts "unit #{flash.unit}"
puts "JEDEC id: #{flash.transfer(0x9f, 3).bytes[0, 3].map { |b| b.to_s(16) }.join(" ")}"

flash.write(0x06)                                       # write enable
flash.write(0x02, 0x00, 0x01, 0x00, "hello, flash")     # page program
sleep 0.01
p flash.transfer([0x03, 0x00, 0x01, 0x00], 12).byteslice(4, 12)

# the same command with its bits the other way round, sent LSB first
flash.setmode(first_bit: SPI::LSB_FIRST)
puts "LSB first: #{flash.transfer(0xf9, 3).bytes[0, 3].map { |b| b.to_s(16) }.join(" ")}"
