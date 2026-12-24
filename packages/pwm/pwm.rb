# PWM, after the PWM class of the mruby /
# mruby/c peripheral interface guide
# (github.com/mruby/microcontroller-peripheral-interface-guide): an output
# pin with a frequency and a duty cycle in percent. The chip
# has one frequency for each two pins, GPIO0 and 1, 2 and 3 and so on, whose
# duty cycles are their own; and of two pins 16 apart (GPIO0 and 16) only
# one can be a PWM at a time. The C half is pwm.c in this package.
module PicoPWM
  ffi_func :rpspinel_pwm_open, [:int], :int
  ffi_func :rpspinel_pwm_close, [:int], :void
  ffi_func :rpspinel_pwm_set, [:int, :int, :double], :int
  ffi_func :rpspinel_pwm_holder, [:int], :int
  ffi_func :rpspinel_pwm_running, [:int], :int
  ffi_func :rpspinel_pwm_slice_frequency, [:int], :int
  ffi_func :rpspinel_pwm_in_use, [], :int
  ffi_func :rpspinel_err_name, [:int], :str
end

class PWM
  attr_reader :pin #: Integer

  # PWM.new(1) takes the pin without starting it; PWM.new(1, frequency:
  # 440) starts at 50% duty, PWM.new(1, frequency: 440, duty: 30) at 30%.
  #: (Integer, ?frequency: top, ?freq: top, ?duty: top) -> void
  def initialize(pin, frequency: nil, freq: nil, duty: nil)
    @pin = pin
    channel = PicoPWM.rpspinel_pwm_open(pin)
    raise ArgumentError, "GPIO#{pin} cannot output PWM" if channel == -2
    if channel < 0
      raise ArgumentError, "PWM: GPIO#{pin} shares its channel with GPIO#{PicoPWM.rpspinel_pwm_holder(pin)}, a PWM already"
    end
    @channel = channel
    @frequency = 0
    @duty = clamp_percent(duty.nil? ? 50 : duty)
    hz = freq || frequency
    return if hz.nil?
    begin
      run(hz.round)
    rescue ArgumentError => e
      PicoPWM.rpspinel_pwm_close(@channel)
      raise e
    end
  end

  # Starts the output at freq Hz (rounded to a whole Hz, 9 at least) or
  # changes the frequency, keeping the duty cycle. 0 stops it, low.
  #: (top) -> nil
  def frequency(freq)
    raise ArgumentError, "PWM: negative frequency #{freq}" if freq < 0
    run(freq.round)
    nil
  end

  # The same as frequency, by the length of one cycle in microseconds.
  #: (top) -> nil
  def period_us(micro_sec)
    raise ArgumentError, "PWM: negative period #{micro_sec}" if micro_sec < 0
    run(micro_sec == 0 ? 0 : (1_000_000.0 / micro_sec).round)
    nil
  end

  # The duty cycle, 0 to 100 percent; kept for a later start while the
  # output is stopped.
  #: (top) -> nil
  def duty(percent)
    @duty = clamp_percent(percent)
    run(@frequency) if @frequency > 0
    nil
  end

  # The duty cycle by how long the output is high in each cycle; longer than
  # a cycle is 100%. Needs a frequency to measure the cycle by.
  #: (top) -> nil
  def pulse_width_us(micro_sec)
    raise ArgumentError, "PWM: GPIO#{@pin} has no frequency yet" if @frequency == 0
    duty(micro_sec * @frequency / 10_000.0)
  end

  private

  def clamp_percent(percent)
    p = percent.to_f
    return 0.0 if p < 0
    return 100.0 if p > 100
    p
  end

  def run(hz)
    err = PicoPWM.rpspinel_pwm_set(@channel, hz, @duty / 100.0)
    if err != 0
      # a frequency that failed leaves the output stopped (pwm.c)
      @frequency = 0 if PicoPWM.rpspinel_pwm_running(@channel) == 0
      if err == PicoPWM.rpspinel_pwm_in_use
        raise ArgumentError, "PWM: GPIO#{@pin} at #{hz} Hz: GPIO#{@pin ^ 1}'s pair runs at " \
                             "#{PicoPWM.rpspinel_pwm_slice_frequency(@channel)} Hz"
      end
      raise ArgumentError, "PWM: GPIO#{@pin} at #{hz} Hz failed (#{PicoPWM.rpspinel_err_name(err)})"
    end
    @frequency = hz
  end
end
