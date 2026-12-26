# The gpio, i2c and pwm packages on an ESP32-S3: what the port refuses, and
# in what words. QEMU emulates neither the pins nor I2C, so this shows only
# that the calls get through.
require "gpio"
require "i2c"
require "pwm"

led = GPIO.new(21, GPIO::OUT)
puts "write answers #{led.write(1)}"
puts "I2C's default unit: #{I2C.new(scl_pin: 6, sda_pin: 5).unit}"
puts "the other: #{I2C.new(1, scl_pin: 6, sda_pin: 5).unit}"

[-> { GPIO.new(99, GPIO::OUT) },
 -> { GPIO.new(1, 7) },
 -> { I2C.new(2, scl_pin: 6, sda_pin: 5) },
 -> { I2C.new(scl_pin: 6, sda_pin: 5, frequency: 0) },
 -> { PWM.new(99, frequency: 1000) },
 -> { PWM.new(1, frequency: 80_000_000) }].each do |f|
  f.call
  puts "no error"
rescue ArgumentError => e
  puts "ArgumentError: #{e.message}"
end

# four frequencies at once, on eight pins
pwms = (1..8).map { |pin| PWM.new(pin) }
pwms.each_with_index { |pwm, i| pwm.frequency(((i % 4) + 1) * 1000) }
puts "8 outputs at 4 frequencies"
begin
  pwms[0].frequency(5000)
rescue ArgumentError => e
  puts "ArgumentError: #{e.message}"
end
begin
  PWM.new(9)
rescue ArgumentError => e
  puts "ArgumentError: #{e.message}"
end
