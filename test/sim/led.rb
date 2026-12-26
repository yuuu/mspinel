# The Pico 2's own LED, GPIO25, read back.
require "led"
require "gpio"

def level = MspinelGPIO.mspinel_gpio_read(25)

LED.on
p [LED.on?, level]
LED.toggle
p [LED.on?, level]
LED.toggle
p [LED.on?, level]
LED.off
p [LED.on?, level]
