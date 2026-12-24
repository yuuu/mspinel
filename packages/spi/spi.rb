# SPI controller, after the SPI class of the mruby / mruby/c
# peripheral interface guide
# (github.com/mruby/microcontroller-peripheral-interface-guide): full-duplex
# transfers in 8-bit units. The guide leaves the chip select to GPIO; here
# cs_pin: also has any pin driven low for each read, write or transfer. The C half is spi.c in this package.
module PicoSPI
  ffi_func :rpspinel_spi_unit_count, [], :int
  ffi_func :rpspinel_spi_unit_of, [:int], :int
  ffi_func :rpspinel_spi_open, [:int, :int, :int, :int], :int
  ffi_func :rpspinel_spi_device, [:int, :int, :int, :int, :int], :int
  ffi_func :rpspinel_spi_transfer, [:int, :str, :ptr, :int], :int
  ffi_func :rpspinel_err_name, [:int], :str
end

class SPI
  MSB_FIRST = 0
  LSB_FIRST = 1

  attr_reader :unit #: Integer

  # SPI.new(sck_pin: 18, copi_pin: 19, cipo_pin: 16) at 1 MHz, mode 0, MSB
  # first. The chip wires each unit to pins of its own: GPIO0-7 and 16-23
  # are unit 0's, GPIO8-15 and 24-29 unit 1's, and of each four the first
  # is CIPO (RX), the third SCK and the fourth COPI (TX). So sck_pin tells
  # the unit, which may be left out. A data pin left out is not used (no
  # cipo_pin for a device that is only written to).
  #: (?Integer?, ?unit: Integer?, ?frequency: Integer, ?mode: Integer, ?first_bit: Integer,
  #   ?sck_pin: Integer?, ?copi_pin: Integer?, ?cipo_pin: Integer?, ?cs_pin: Integer?) -> void
  def initialize(id = nil, unit: nil, frequency: 1_000_000, mode: 0,
                 first_bit: MSB_FIRST, sck_pin: nil, copi_pin: nil,
                 cipo_pin: nil, cs_pin: nil)
    raise ArgumentError, "SPI: sck_pin is required" if sck_pin.nil?
    wired = PicoSPI.rpspinel_spi_unit_of(sck_pin)
    @unit = unit || id || wired
    if @unit >= PicoSPI.rpspinel_spi_unit_count || (@unit < 0 && wired >= 0)
      raise ArgumentError, "SPI#{@unit}: no such unit"
    end
    if wired < 0 || wired != @unit
      raise ArgumentError, "SPI: GPIO#{sck_pin} is not #{@unit < 0 ? "an" : "unit #{@unit}'s"} SCK"
    end
    check(PicoSPI.rpspinel_spi_open(@unit, sck_pin, copi_pin || -1, cipo_pin || -1), "setup")
    configure(frequency, mode, first_bit, cs_pin || -1)
  end

  # Changes the clock, mode, bit order or chip select given; the others
  # stay. (The bus pins are fixed by the constructor.)
  #: (?frequency: Integer?, ?mode: Integer?, ?first_bit: Integer?, ?cs_pin: Integer?) -> nil
  def setmode(frequency: nil, mode: nil, first_bit: nil, cs_pin: nil)
    configure(frequency || @frequency, mode || @mode, first_bit || @first_bit,
              cs_pin || @cs_pin)
    nil
  end

  # read_bytes bytes, clocked in while 0 goes out.
  #: (Integer) -> String
  def read(read_bytes)
    raise ArgumentError, "negative length #{read_bytes} given" if read_bytes < 0
    xfer("\0".b * read_bytes, true)
  end

  # The outputs, each an Integer (a byte), an Array of them or a String,
  # go out in one transfer; what comes in is dropped.
  #   spi.write(0x02, 0xee, 0xad, 0x00, data_string)
  #: (*untyped) -> nil
  def write(*outputs)
    xfer(pack(outputs), false)
    nil
  end

  # Clocks outputs (an Integer, an Array of them or a String) out, then
  # additional_read_bytes more zero bytes, and answers every byte that came
  # in meanwhile: spi.transfer(0x05, 1) is two bytes long.
  #: (top, ?Integer) -> String
  def transfer(outputs, additional_read_bytes = 0)
    raise ArgumentError, "negative length #{additional_read_bytes} given" if additional_read_bytes < 0
    xfer(pack([outputs]) + "\0".b * additional_read_bytes, true)
  end

  private

  def check(err, what)
    return if err == 0
    raise ArgumentError, "SPI#{@unit}: #{what} failed (#{PicoSPI.rpspinel_err_name(err)})"
  end

  # The settings are kept once the C side has taken them.
  def configure(frequency, mode, first_bit, cs_pin)
    check(PicoSPI.rpspinel_spi_device(@unit, frequency, mode, first_bit == LSB_FIRST ? 1 : 0, cs_pin),
          "setup")
    @frequency = frequency
    @mode = mode
    @first_bit = first_bit
    @cs_pin = cs_pin
  end

  def xfer(data, keep)
    len = data.bytesize
    return "".b if len == 0
    if keep
      buf = IO::Buffer.new(len)
      err = PicoSPI.rpspinel_spi_transfer(@unit, data, buf, len)
    else
      err = PicoSPI.rpspinel_spi_transfer(@unit, data, nil, len)
    end
    raise IOError, "SPI#{@unit}: transfer failed (#{PicoSPI.rpspinel_err_name(err)})" if err != 0
    keep ? buf.get_string(0, len) : "".b
  end

  def pack(outputs)
    s = "".b
    outputs.each do |o|
      case o
      when Integer then s << (o & 0xff).chr
      when String then s << o.b
      when Array then o.each { |b| s << (b & 0xff).chr }
      else raise ArgumentError, "SPI: cannot send #{o.inspect}"
      end
    end
    s
  end
end
