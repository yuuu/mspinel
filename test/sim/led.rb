# The Pico 2's own LED, GPIO25, read back.
require "led"

module PicoGPIO
  ffi_func :rpspinel_gpio_read, [:int], :int
end

def level = PicoGPIO.rpspinel_gpio_read(25)

LED.on
p [LED.on?, level]
LED.toggle
p [LED.on?, level]
LED.toggle
p [LED.on?, level]
LED.off
p [LED.on?, level]
