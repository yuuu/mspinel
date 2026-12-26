# GPIO: a pin set up as input, output or both, with its pull-up
# or pull-down resistor on or neither, written and read as 0/1. The C half
# is each port's (include/mspinel_gpio.h, ports/).
module MspinelGPIO
  ffi_const :MSPINEL_GPIO_IN, 1
  ffi_const :MSPINEL_GPIO_OUT, 2
  ffi_const :MSPINEL_GPIO_IN_OUT, 3
  ffi_const :MSPINEL_GPIO_PULL_NONE, 0
  ffi_const :MSPINEL_GPIO_PULL_UP, 1
  ffi_const :MSPINEL_GPIO_PULL_DOWN, 2
  ffi_func :mspinel_gpio_setup, [:int, :int, :int], :int
  ffi_func :mspinel_gpio_write, [:int, :int], :int
  ffi_func :mspinel_gpio_read, [:int], :int
  ffi_func :mspinel_err_name, [:int], :str
end

class GPIO
  IN = MspinelGPIO::MSPINEL_GPIO_IN
  OUT = MspinelGPIO::MSPINEL_GPIO_OUT
  IN_OUT = MspinelGPIO::MSPINEL_GPIO_IN_OUT

  PULL_NONE = MspinelGPIO::MSPINEL_GPIO_PULL_NONE
  PULL_UP = MspinelGPIO::MSPINEL_GPIO_PULL_UP
  PULL_DOWN = MspinelGPIO::MSPINEL_GPIO_PULL_DOWN

  HIGH = 1
  LOW = 0

  attr_reader :pin #: Integer

  #: (Integer, Integer, ?Integer) -> void
  def initialize(pin, mode, pull = PULL_NONE)
    @pin = pin
    err = MspinelGPIO.mspinel_gpio_setup(pin, mode, pull)
    raise ArgumentError, "GPIO#{pin}: setup failed (#{MspinelGPIO.mspinel_err_name(err)})" if err != 0
  end

  #: (Integer) -> Integer
  def write(level)
    err = MspinelGPIO.mspinel_gpio_write(@pin, level)
    raise ArgumentError, "GPIO#{@pin}: write failed (#{MspinelGPIO.mspinel_err_name(err)})" if err != 0
    level
  end

  #: () -> Integer
  def high = write(HIGH)
  #: () -> Integer
  def low = write(LOW)
  #: () -> Integer
  def read = MspinelGPIO.mspinel_gpio_read(@pin)
  #: () -> bool
  def high? = read == HIGH
end
