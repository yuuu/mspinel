# A quadrature encoder counted in hardware, after PicoRuby's PulseCounter
# (picoruby-pulse_counter): the A/B phases are decoded at x4 (every edge of
# both), so reading the count is all that is left to the program. The count
# is signed, its sign the direction, and is 32 bits wide. The C half is each
# port's (include/mspinel_pulse_counter.h, ports/).
#
# How many there can be is the chip's: an RP2350 counts with a PIO state
# machine each, of its twelve (eight on a Pico 2 W, whose Wi-Fi has a PIO
# block); an ESP32 with a PCNT unit each (4 on the ESP32-S3; none on the
# ESP32-C2 and -C3).
module MspinelPulseCounter
  ffi_func :mspinel_pulse_counter_open, [:int, :int, :int, :int], :int
  ffi_func :mspinel_pulse_counter_count, [:int], :int
  ffi_func :mspinel_pulse_counter_clear, [:int], :int
  ffi_func :mspinel_err_name, [:int], :str
  ffi_func :mspinel_reason, [], :str
end

class PulseCounter
  attr_reader :pin_a, :pin_b #: Integer

  # PulseCounter.new(5, 6) counts up while B leads A, as PicoRuby's does;
  # swap the pins to turn the sign around. Pulses shorter than glitch_ns are
  # ignored (0: none are), and pull_up: false leaves the pins' pull-ups off.
  #
  # On an RP2350 the two must be side by side (GPIO5 and 6, say). They are
  # sampled every glitch_ns nanoseconds (4 million at most; 0: every 67):
  # a shorter pulse is mostly not seen, and one that is counts up and down
  # again, but an encoder must not make two edges within that time. On an
  # ESP32 any two pins do, and glitch_ns is 12700 or so at most.
  #: (Integer, Integer, ?glitch_ns: Integer, ?pull_up: bool) -> void
  def initialize(pin_a, pin_b, glitch_ns: 1000, pull_up: true)
    @pin_a = pin_a
    @pin_b = pin_b
    @slot = MspinelPulseCounter.mspinel_pulse_counter_open(pin_a, pin_b, glitch_ns, pull_up ? 1 : 0)
    raise ArgumentError, "#{name}: #{MspinelPulseCounter.mspinel_reason}" if @slot < 0
  end

  # The count since the start or the last clear.
  #: () -> Integer
  def count = MspinelPulseCounter.mspinel_pulse_counter_count(@slot)

  # Sets the count back to 0.
  #: () -> nil
  def clear
    err = MspinelPulseCounter.mspinel_pulse_counter_clear(@slot)
    raise IOError, "#{name}: clear failed (#{MspinelPulseCounter.mspinel_err_name(err)})" if err != 0
    nil
  end

  private

  def name = "PulseCounter(GPIO#{@pin_a}, GPIO#{@pin_b})"
end
