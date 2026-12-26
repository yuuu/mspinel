# The led package over the gpio package's host port, as on a XIAO ESP32S3
# (tools/host_test.rb), whose LED is on GPIO21 and lights when it is low.
require "led"
require "gpio"
require_relative "support/assert"

module GPIOStub
  ffi_func :stub_gpio_fail_write, [:int], :void
  ffi_func :stub_gpio_fail_setup, [:int], :void
  ffi_func :stub_gpio_setup_arg, [:int], :int
end

PICO_ERROR_INVALID_ARG = -5

def level = MspinelGPIO.mspinel_gpio_read(21)

test("a pin that cannot be set up raises, and is tried again") do
  GPIOStub.stub_gpio_fail_setup(PICO_ERROR_INVALID_ARG)
  assert_equal "LED: GPIO21: PICO_ERROR_INVALID_ARG", assert_raises(IOError) { LED.on }
  assert !LED.on?
end

test("the level is the one that lights this board's") do
  assert_equal true, LED.on
  assert_equal([21, GPIO::OUT, GPIO::PULL_NONE], (0..2).map { |i| GPIOStub.stub_gpio_setup_arg(i) })
  assert_equal 0, level
  assert_equal false, LED.off
  assert_equal 1, level
end

test("toggle turns it over") do
  LED.toggle
  assert_equal [true, 0], [LED.on?, level]
  LED.toggle
  assert_equal [false, 1], [LED.on?, level]
end

test("a failed write leaves on? as it was") do
  GPIOStub.stub_gpio_fail_write(PICO_ERROR_INVALID_ARG)
  assert_raises(IOError) { LED.on }
  assert !LED.on?
end

finish
