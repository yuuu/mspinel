# The board itself. Machine.sleep(seconds) waits as Kernel#sleep does:
# seconds may be fractional, and the seconds slept come back rounded.
# Machine.reset restarts the chip, as the reset button does (MicroPython's
# machine.reset): it does not return. Machine.unique_id is the board's serial
# number.
module PicoMachine
  ffi_func :rpspinel_machine_sleep, [:double], :void
  ffi_func :rpspinel_machine_reset, [], :void
  ffi_func :rpspinel_machine_unique_id, [], :str
end

module Machine
  #: (top) -> Integer
  def self.sleep(seconds)
    raise ArgumentError, "time interval must not be negative" if seconds < 0
    PicoMachine.rpspinel_machine_sleep(seconds.to_f)
    seconds.round
  end

  #: () -> void
  def self.reset
    PicoMachine.rpspinel_machine_reset
  end

  # 16 hexadecimal digits, each board's own
  #: () -> String
  def self.unique_id
    PicoMachine.rpspinel_machine_unique_id
  end
end
