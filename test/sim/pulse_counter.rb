# Two PIO state machines counting phases the program itself drives.
require "gpio"
require "pulse_counter"

# drives the pins of a counter that is set up already
class Knob
  STEPS = [[0, 0], [1, 0], [1, 1], [0, 1]]

  def initialize(pin_a, pin_b)
    @a = GPIO.new(pin_a, GPIO::OUT)
    @b = GPIO.new(pin_b, GPIO::OUT)
    @at = 0
  end

  # edges > 0: A leads
  def turn(edges)
    edges.abs.times do
      @at = (@at + (edges > 0 ? 1 : -1)) % 4
      @a.write(STEPS[@at][0])
      @b.write(STEPS[@at][1])
      sleep 0.00002
    end
  end
end

forward = PulseCounter.new(10, 11)
backward = PulseCounter.new(13, 12, glitch_ns: 0)
p [forward.count, backward.count]
x = Knob.new(10, 11)
y = Knob.new(13, 12)
sleep 0.0001
forward.clear
backward.clear
x.turn(-100)
y.turn(-7)
p [forward.count, backward.count]
x.turn(130)
p [forward.count, backward.count]
p forward.clear
x.turn(-1)
p forward.count

more = (0...10).map { |i| PulseCounter.new(i * 2 % 8, i * 2 % 8 + 1) }
p more.size
begin
  PulseCounter.new(14, 15)
rescue ArgumentError => e
  puts "ArgumentError: #{e.message}"
end
