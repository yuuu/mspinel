require "board"
require "pulse_counter"

# Counts a quadrature encoder (a geared motor's Hall encoder, a rotary
# knob) and prints the count, its change and the speed ten times a second.
# Turn it one way and the count goes up; turn it the other way and it goes
# down. Swap the pins to reverse the sign.
#
# Wiring, to the board's PIN_A and PIN_B:
#   phase A to GPIO14 (pin 19) and phase B to GPIO15 (pin 20) of a Pico 2, D4
#   and D5 of a XIAO ESP32S3; the encoder's VCC to 3V3 and GND to GND; the internal pull-ups let open-collector outputs
#   be read
#
#   bundle exec rake flash monitor PROJECT=examples/encoder
PERIOD = 0.1

encoder = PulseCounter.new(Board::PIN_A, Board::PIN_B)
last = encoder.count
loop do
  sleep PERIOD
  count = encoder.count
  delta = count - last
  last = count
  puts "count #{count}  #{delta >= 0 ? "+" : ""}#{delta}  #{(delta / PERIOD).round} counts/s"
end
