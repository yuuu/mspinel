# Pins as the chip has them: an output read back, pulls on open inputs.
require "gpio"

out = GPIO.new(1, GPIO::OUT)
out.high
print out.read, " "
out.low
print out.read, " "
out.write(1)
puts out.read
puts "pulled down: #{GPIO.new(5, GPIO::IN, GPIO::PULL_DOWN).read}"
up = GPIO.new(6, GPIO::IN, GPIO::PULL_UP)
puts "pulled up: #{up.read}, high?: #{up.high?}"
io = GPIO.new(2, GPIO::IN_OUT, GPIO::PULL_UP)
io.write(0)
puts "driven low against its pull-up: #{io.read}"
begin
  GPIO.new(99, GPIO::OUT)
rescue ArgumentError => e
  puts "ArgumentError: #{e.message}"
end
