# A quadrature encoder counted in hardware by a PIO state machine,
# after PicoRuby's PulseCounter (picoruby-pulse_counter): the A/B phases
# are decoded at x4 (every edge of both), so reading the count is all that
# is left to the program. The count is signed, its sign the direction, and
# is 32 bits wide. Each PulseCounter takes one state machine of the twelve
# (eight on a Pico 2 W, whose Wi-Fi has a PIO block). The C half is
# pulse_counter.c in this package.
module PicoPulseCounter
  ffi_func :rpspinel_pulse_counter_new, [], :int
  ffi_func :rpspinel_pulse_counter_setup, [:int, :int, :int, :int, :int], :int
  ffi_func :rpspinel_pulse_counter_close, [:int], :void
  ffi_func :rpspinel_pulse_counter_count, [:int], :int
  ffi_func :rpspinel_pulse_counter_clear, [:int], :int
  ffi_func :rpspinel_pulse_counter_none_left, [], :int
  ffi_func :rpspinel_err_name, [:int], :str
end

class PulseCounter
  attr_reader :pin_a, :pin_b #: Integer

  # PulseCounter.new(5, 6) counts up while B leads A, as PicoRuby's does;
  # swap the pins to turn the sign around. The two must be side by side
  # (GPIO5 and 6, say). They are sampled every glitch_ns nanoseconds (4
  # million at most; 0: as fast as can be, every 67 ns): a shorter pulse is
  # mostly not seen, and one that is counts up and down again. An encoder
  # must not make two edges within that time. pull_up: false leaves the pins'
  # pull-ups off.
  #: (Integer, Integer, ?glitch_ns: Integer, ?pull_up: bool) -> void
  def initialize(pin_a, pin_b, glitch_ns: 1000, pull_up: true)
    @pin_a = pin_a
    @pin_b = pin_b
    slot = PicoPulseCounter.rpspinel_pulse_counter_new
    raise ArgumentError, "PulseCounter: too many counters" if slot < 0
    if pin_a - pin_b != 1 && pin_b - pin_a != 1
      PicoPulseCounter.rpspinel_pulse_counter_close(slot)
      raise ArgumentError, "#{name}: the pins must be side by side"
    end
    err = PicoPulseCounter.rpspinel_pulse_counter_setup(slot, pin_a, pin_b, glitch_ns, pull_up ? 1 : 0)
    if err != 0
      PicoPulseCounter.rpspinel_pulse_counter_close(slot)
      raise ArgumentError, setup_error(err)
    end
    @slot = slot
  end

  # The count since the start or the last clear.
  #: () -> Integer
  def count = PicoPulseCounter.rpspinel_pulse_counter_count(@slot)

  # Sets the count back to 0.
  #: () -> nil
  def clear
    err = PicoPulseCounter.rpspinel_pulse_counter_clear(@slot)
    raise IOError, "#{name}: clear failed (#{PicoPulseCounter.rpspinel_err_name(err)})" if err != 0
    nil
  end

  private

  def name = "PulseCounter(GPIO#{@pin_a}, GPIO#{@pin_b})"

  def setup_error(err)
    if err == PicoPulseCounter.rpspinel_pulse_counter_none_left
      "#{name}: every PIO state machine is taken"
    else
      "#{name}: setup failed (#{PicoPulseCounter.rpspinel_err_name(err)})"
    end
  end
end
