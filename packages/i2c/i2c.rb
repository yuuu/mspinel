# I2C controller, after the I2C class of the mruby / mruby/c
# peripheral interface guide
# (github.com/mruby/microcontroller-peripheral-interface-guide): 7-bit
# addresses, write, read and write-then-read, plus a bus scan. The guide's
# low-level methods (send_start, raw_read and the rest) are left out: the
# driver runs whole transactions. The C half is each port's
# (include/mspinel_i2c.h, ports/).
module MspinelI2C
  ffi_const :MSPINEL_I2C_ANY_UNIT, -1
  ffi_const :MSPINEL_I2C_NO_UNIT, -1
  ffi_const :MSPINEL_I2C_BAD_PINS, -2
  ffi_const :MSPINEL_I2C_NO_DEVICE, 1
  ffi_func :mspinel_i2c_unit_for, [:int, :int, :int], :int
  ffi_func :mspinel_i2c_open, [:int, :int, :int, :int], :int
  ffi_func :mspinel_i2c_write, [:int, :int, :str, :int, :int], :int
  ffi_func :mspinel_i2c_read, [:int, :int, :str, :int, :ptr, :int, :int], :int
  ffi_func :mspinel_i2c_probe, [:int, :int, :int], :int
  ffi_func :mspinel_err_name, [:int], :str
end

class I2C
  # how long a transaction may take before it fails, and how long the scan
  # waits for each address
  TIMEOUT_MS = 1000
  SCAN_TIMEOUT_MS = 50

  attr_reader :unit, :frequency #: Integer

  # I2C.new(scl_pin: 5, sda_pin: 4) at 100 kHz, or
  # I2C.new(1, frequency: 400_000, scl_pin: 3, sda_pin: 2). The unit may be
  # left out: where the chip wires each unit to pins of its own the pins
  # tell it, and elsewhere it is 0. On an RP2350 SDA is on an even pin and
  # SCL on the odd one after: GPIO0/1, 4/5, 8/9 and so on are unit 0's,
  # GPIO2/3, 6/7, 10/11 and so on unit 1's. An ESP32 takes any pins.
  #: (?Integer?, ?unit: Integer?, ?frequency: Integer, ?freq: Integer?, ?scl_pin: Integer?,
  #   ?sda_pin: Integer?) -> void
  def initialize(id = nil, unit: nil, frequency: 100_000, freq: nil,
                 scl_pin: nil, sda_pin: nil)
    raise ArgumentError, "I2C: scl_pin and sda_pin are required" if scl_pin.nil? || sda_pin.nil?
    given = unit || id
    raise ArgumentError, "I2C#{given}: no such unit" if !given.nil? && given < 0
    @unit = MspinelI2C.mspinel_i2c_unit_for(given || MspinelI2C::MSPINEL_I2C_ANY_UNIT, scl_pin, sda_pin)
    raise ArgumentError, "I2C#{given}: no such unit" if @unit == MspinelI2C::MSPINEL_I2C_NO_UNIT
    if @unit == MspinelI2C::MSPINEL_I2C_BAD_PINS
      raise ArgumentError, "I2C: GPIO#{scl_pin} and GPIO#{sda_pin} are not the SCL and SDA of #{given.nil? ? "one unit" : "unit #{given}"}"
    end
    @frequency = freq || frequency
    err = MspinelI2C.mspinel_i2c_open(@unit, scl_pin, sda_pin, @frequency)
    raise ArgumentError, "I2C#{@unit}: setup failed (#{MspinelI2C.mspinel_err_name(err)})" if err != 0
  end

  # Reads read_bytes bytes from the device at i2c_adrs_7. Bytes given after
  # them (as for write) are written first, then a repeated start begins the
  # read: i2c.read(0x45, 3, 0xf3, 0x2d).
  #: (Integer, Integer, *untyped) -> String
  def read(i2c_adrs_7, read_bytes, *param)
    check_address(i2c_adrs_7)
    raise ArgumentError, "negative length #{read_bytes} given" if read_bytes < 0
    return "".b if read_bytes == 0
    out = pack(param)
    buf = IO::Buffer.new(read_bytes)
    err = MspinelI2C.mspinel_i2c_read(@unit, i2c_adrs_7, out, out.bytesize, buf, read_bytes, TIMEOUT_MS)
    check(err, "read from", i2c_adrs_7)
    buf.get_string(0, read_bytes)
  end

  # Writes the outputs, each an Integer (a byte), an Array of them or a
  # String, to the device at i2c_adrs_7; answers the bytes written.
  #   i2c.write(0x50, 0x00, 0x80, data_string)
  #: (Integer, *untyped) -> Integer
  def write(i2c_adrs_7, *outputs)
    check_address(i2c_adrs_7)
    data = pack(outputs)
    err = if data.bytesize == 0
            MspinelI2C.mspinel_i2c_probe(@unit, i2c_adrs_7, TIMEOUT_MS)
          else
            MspinelI2C.mspinel_i2c_write(@unit, i2c_adrs_7, data, data.bytesize, TIMEOUT_MS)
          end
    check(err, "write to", i2c_adrs_7)
    data.bytesize
  end

  # The addresses from 0x08 to 0x77 a device answers with an ACK.
  #: () -> Array[Integer]
  def scan
    found = []
    (0x08..0x77).each do |addr|
      err = MspinelI2C.mspinel_i2c_probe(@unit, addr, SCAN_TIMEOUT_MS)
      if err == 0
        found << addr
      elsif err != MspinelI2C::MSPINEL_I2C_NO_DEVICE
        raise IOError, "I2C#{@unit}: scan failed at 0x#{addr.to_s(16)} (#{MspinelI2C.mspinel_err_name(err)})"
      end
    end
    found
  end

  private

  def check_address(addr)
    raise ArgumentError, "I2C#{@unit}: address #{addr} is not 7-bit" if addr < 0 || addr > 0x7f
  end

  def check(err, what, addr)
    return if err == 0
    raise IOError, "I2C#{@unit}: no device answers at 0x#{addr.to_s(16)}" if err == MspinelI2C::MSPINEL_I2C_NO_DEVICE
    raise IOError, "I2C#{@unit}: #{what} 0x#{addr.to_s(16)} failed (#{MspinelI2C.mspinel_err_name(err)})"
  end

  def pack(outputs)
    s = "".b
    outputs.each do |o|
      case o
      when Integer then s << (o & 0xff).chr
      when String then s << o.b
      when Array then o.each { |b| s << (b & 0xff).chr }
      else raise ArgumentError, "I2C: cannot send #{o.inspect}"
      end
    end
    s
  end
end
