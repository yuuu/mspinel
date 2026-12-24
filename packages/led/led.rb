# The LED on the board itself, wherever the board has it: on GPIO25 of a
# Pico 2, behind the Wi-Fi chip of a Pico 2 W (whose driver the first LED
# call then starts, which takes about a second).
#
#   LED.on
#   LED.toggle
#   LED.off
#
# A board without one raises IOError. The C half is led.c in this package.
module PicoLED
  ffi_func :rpspinel_led_init, [], :int
  ffi_func :rpspinel_led_put, [:int], :void
  ffi_func :rpspinel_err_name, [:int], :str
end

module LED
  @on = false

  #: () -> bool
  def self.on = write(true)
  #: () -> bool
  def self.off = write(false)
  #: () -> bool
  def self.toggle = write(!@on)
  # Is it lit (by this program)?
  #: () -> bool
  def self.on? = @on

  #: (bool) -> bool
  def self.write(lit)
    err = PicoLED.rpspinel_led_init
    raise IOError, "LED: #{PicoLED.rpspinel_err_name(err)}" if err != 0
    PicoLED.rpspinel_led_put(lit ? 1 : 0)
    @on = lit
  end
end
