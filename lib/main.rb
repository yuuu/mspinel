require "board"
require "gpio"
require "led"
require "machine"

# The LED on the board, and a push button from the board's PIN_B (a Pico 2's
# GPIO15, pin 20 in the corner; a XIAO's D5) to GND, so the pin needs its
# pull-up.
button = GPIO.new(Board::PIN_B, GPIO::IN, GPIO::PULL_UP)

# Output alone first: blink three times.
3.times do
  LED.on
  Machine.sleep(0.2)
  LED.off
  Machine.sleep(0.2)
end
puts "blinked; the LED now follows the button"

# Then input: the LED is lit while the button is held.
last = -1
loop do
  level = button.read
  if level != last
    LED.write(level == GPIO::LOW)
    puts(level == GPIO::LOW ? "button pressed" : "button released")
    last = level
  end
  Machine.sleep(0.01)
end
