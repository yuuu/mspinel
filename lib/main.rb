require "gpio"
require "led"
require "machine"

# A Raspberry Pi Pico 2 or Pico 2 W: the LED on the board, and a push button
# from GPIO15 (pin 20, the corner) to GND (pin 18), so GPIO15 needs its
# pull-up.
button = GPIO.new(15, GPIO::IN, GPIO::PULL_UP)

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
