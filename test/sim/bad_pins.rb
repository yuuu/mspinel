# A pin the chip lacks, or does not wire to the peripheral, raises
# ArgumentError from every package.
require "gpio"
require "pwm"
require "i2c"
require "uart"
require "spi"
require "pulse_counter"

[-> { GPIO.new(99, GPIO::OUT) },
 -> { GPIO.new(-1, GPIO::OUT) },
 -> { GPIO.new(1, 7) },
 -> { PWM.new(99, frequency: 1000) },
 -> { I2C.new(scl_pin: 99, sda_pin: 4) },
 -> { I2C.new(scl_pin: 4, sda_pin: 5) },
 -> { I2C.new(scl_pin: 5, sda_pin: 4, frequency: 0) },
 -> { UART.new(1, txd_pin: 99, rxd_pin: 5) },
 -> { UART.new(1, txd_pin: 0, rxd_pin: 1) },
 -> { UART.new(2) },
 -> { SPI.new(sck_pin: 99) },
 -> { SPI.new(sck_pin: 18, copi_pin: 16, cipo_pin: 19) },
 -> { SPI.new(sck_pin: 18, cs_pin: 70) },
 -> { PulseCounter.new(99, 98) }].each do |f|
  f.call
  puts "no error"
rescue ArgumentError => e
  puts "ArgumentError: #{e.message}"
end
