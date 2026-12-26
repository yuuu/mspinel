require "led"

# Blinks the board's own LED. Nothing to wire.
#
#   bundle exec rake flash monitor PROJECT=examples/blink
#   bundle exec rake flash monitor PROJECT=examples/blink BOARD=pico2_w
#   bundle exec rake flash monitor PROJECT=examples/blink BOARD=xiao_esp32s3
loop do
  LED.toggle
  puts LED.on? ? "on" : "off"
  sleep 0.5
end
