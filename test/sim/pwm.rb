# The duty cycle as read back from the pin, and what two pins of a slice
# share.
require "pwm"

# how much of the time the pin is high, in percent, to the nearest 5
def high_percent(pin, samples = 30_000)
  high = 0
  samples.times { high += MspinelGPIO.mspinel_gpio_read(pin) }
  ((high * 20.0 / samples).round * 5)
end

module MspinelGPIO
  ffi_func :mspinel_gpio_read, [:int], :int
end

a = PWM.new(2, frequency: 10_007, duty: 25)
b = PWM.new(3, frequency: 10_007, duty: 75)
puts "A #{high_percent(2)}%, B #{high_percent(3)}%"
a.duty(0)
b.duty(100)
puts "A #{high_percent(2)}%, B #{high_percent(3)}%"
a.pulse_width_us(50)
puts "50 us of 100: #{high_percent(2)}%"

begin
  a.frequency(2000)
rescue ArgumentError => e
  puts "ArgumentError: #{e.message}"
end
b.frequency(0)
puts "B stopped: #{high_percent(3)}%"
a.frequency(2000)
puts "A alone at another frequency: #{high_percent(2)}%"

[-> { PWM.new(18, frequency: 50) }, -> { a.frequency(-1) }, -> { PWM.new(4, frequency: 1) },
 -> { PWM.new(4).pulse_width_us(10) }].each do |f|
  f.call
rescue ArgumentError => e
  puts "ArgumentError: #{e.message}"
end
PWM.new(4, frequency: 9)
PWM.new(6, frequency: 20_000_000)
puts "9 Hz and 20 MHz"
