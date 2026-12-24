# GPIO: a pin set up as input, output or both, with its pull-up
# or pull-down resistor on or neither, written and read as 0/1. The C half
# is gpio.c in this package.
#
# A pin with PULL_DOWN set as an input alone works around the RP2350's
# erratum E9 (its input holds itself high against the pull-down); one that
# is an output too does not.
module PicoGPIO
  ffi_func :rpspinel_gpio_mode_input, [], :int
  ffi_func :rpspinel_gpio_mode_output, [], :int
  ffi_func :rpspinel_gpio_mode_input_output, [], :int
  ffi_func :rpspinel_gpio_pull_none, [], :int
  ffi_func :rpspinel_gpio_pull_up, [], :int
  ffi_func :rpspinel_gpio_pull_down, [], :int
  ffi_func :rpspinel_gpio_setup, [:int, :int, :int], :int
  ffi_func :rpspinel_gpio_write, [:int, :int], :int
  ffi_func :rpspinel_gpio_read, [:int], :int
  ffi_func :rpspinel_err_name, [:int], :str
end

class GPIO
  IN = PicoGPIO.rpspinel_gpio_mode_input
  OUT = PicoGPIO.rpspinel_gpio_mode_output
  IN_OUT = PicoGPIO.rpspinel_gpio_mode_input_output

  PULL_NONE = PicoGPIO.rpspinel_gpio_pull_none
  PULL_UP = PicoGPIO.rpspinel_gpio_pull_up
  PULL_DOWN = PicoGPIO.rpspinel_gpio_pull_down

  HIGH = 1
  LOW = 0

  attr_reader :pin #: Integer

  #: (Integer, Integer, ?Integer) -> void
  def initialize(pin, mode, pull = PULL_NONE)
    @pin = pin
    err = PicoGPIO.rpspinel_gpio_setup(pin, mode, pull)
    raise ArgumentError, "GPIO#{pin}: setup failed (#{PicoGPIO.rpspinel_err_name(err)})" if err != 0
  end

  #: (Integer) -> Integer
  def write(level)
    err = PicoGPIO.rpspinel_gpio_write(@pin, level)
    raise ArgumentError, "GPIO#{@pin}: write failed (#{PicoGPIO.rpspinel_err_name(err)})" if err != 0
    level
  end

  #: () -> Integer
  def high = write(HIGH)
  #: () -> Integer
  def low = write(LOW)
  #: () -> Integer
  def read = PicoGPIO.rpspinel_gpio_read(@pin)
  #: () -> bool
  def high? = read == HIGH
end
