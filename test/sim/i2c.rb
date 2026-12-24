# A BME280 and an EEPROM on I2C0, by the emulator's models of them.
# sim: -i2c-preset 0:bme280@0x76 -i2c-preset 0:at24cx@0x50
require "i2c"

i2c = I2C.new(scl_pin: 5, sda_pin: 4, frequency: 400_000)
puts "unit #{i2c.unit}: #{i2c.scan.map { |a| "0x#{a.to_s(16)}" }.join(" ")}"
puts "BME280 chip id: 0x#{i2c.read(0x76, 1, 0xd0).bytes[0].to_s(16)}"

puts "wrote #{i2c.write(0x50, 0x01, 0x20, "hello, eeprom")} bytes"
sleep 0.01 # its write cycle
p i2c.read(0x50, 13, 0x01, 0x20)

begin
  i2c.write(0x44, 0x24, 0x00)
rescue IOError => e
  puts "IOError: #{e.message}"
end
puts "and the bus goes on: 0x#{i2c.read(0x76, 1, 0xd0).bytes[0].to_s(16)}"
[-> { i2c.write(0x80, 0) }, -> { i2c.read(0x44, -1) }, -> { I2C.new(5, scl_pin: 5, sda_pin: 4) },
 -> { I2C.new(scl_pin: 5) }].each do |f|
  f.call
rescue ArgumentError => e
  puts "ArgumentError: #{e.message}"
end
