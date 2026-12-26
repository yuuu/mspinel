require "board"

# The LED on the board itself, wherever the board has it (boards/): on a
# GPIO of most, behind the Wi-Fi chip of a Pico 2 W (whose driver the first
# LED call then starts, which takes about a second).
#
#   LED.on
#   LED.toggle
#   LED.off
#
# A board without one raises IOError. The C half is led.c, and each port's
# for the Wi-Fi chip (include/mspinel_led.h, ports/).
module MspinelLED
  ffi_func :mspinel_led_put, [:int, :int, :int], :int
  ffi_func :mspinel_reason, [], :str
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
    err = MspinelLED.mspinel_led_put(Board::LED_PIN, Board::LED_LIT, lit ? 1 : 0)
    raise IOError, "LED: #{MspinelLED.mspinel_reason}" if err != 0
    @on = lit
  end
end
