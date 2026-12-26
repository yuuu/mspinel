# The Ruby side of the spi package over packages/spi/ports/host/spi.c: what it
# hands the C functions, and how their errors surface.
require "spi"
require_relative "support/assert"

module SPIStub
  ffi_func :stub_spi_fail_open, [:int], :void
  ffi_func :stub_spi_fail_device, [:int], :void
  ffi_func :stub_spi_fail_transfer, [:int], :void
  ffi_func :stub_spi_open_arg, [:int], :int
  ffi_func :stub_spi_device_arg, [:int], :int
  ffi_func :stub_spi_transfers, [], :int
  ffi_func :stub_spi_sent_len, [], :int
  ffi_func :stub_spi_sent_byte, [:int], :int
  ffi_func :stub_spi_rx_given, [], :int
end

PICO_ERROR_INVALID_ARG = -5
PICO_ERROR_TIMEOUT = -2

def open_args = (0..3).map { |i| SPIStub.stub_spi_open_arg(i) }
def device_args = (0..4).map { |i| SPIStub.stub_spi_device_arg(i) }
def sent = (0...SPIStub.stub_spi_sent_len).map { |i| SPIStub.stub_spi_sent_byte(i) }

def spi = SPI.new(sck_pin: 18, copi_pin: 19, cipo_pin: 16)

test("defaults: the unit of SCK, 1 MHz, mode 0, MSB first, no chip select, unused pins -1") do
  s = SPI.new(sck_pin: 18, copi_pin: 19)
  assert_equal 0, s.unit
  assert_equal [0, 18, 19, -1], open_args
  assert_equal [0, 1_000_000, 0, 0, -1], device_args
end

test("the settings given reach the device") do
  SPI.new(1, frequency: 8_000_000, mode: 3, first_bit: SPI::LSB_FIRST,
             sck_pin: 10, copi_pin: 11, cipo_pin: 8, cs_pin: 4)
  assert_equal [1, 10, 11, 8], open_args
  assert_equal [1, 8_000_000, 3, 1, 4], device_args
  SPI.new(unit: 1, sck_pin: 14)
  assert_equal 1, open_args[0]
end

test("a unit the chip lacks, or an SCK not the unit's, is refused before the C side is called") do
  SPI.new(sck_pin: 2)
  assert_raises(ArgumentError) { SPI.new(2, sck_pin: 6) }
  assert_raises(ArgumentError) { SPI.new(-1, sck_pin: 6) }
  message = assert_raises(ArgumentError) { SPI.new(1, sck_pin: 6) }
  assert_equal "SPI: GPIO6 is not unit 1's SCK", message
  message = assert_raises(ArgumentError) { SPI.new(sck_pin: 7) }
  assert_equal "SPI: GPIO7 is not an SCK", message
  assert_equal 2, open_args[1], "open was not called"
end

test("sck_pin is required") do
  message = assert_raises(ArgumentError) { SPI.new(copi_pin: 19) }
  assert_equal "SPI: sck_pin is required", message
end

test("a setup error raises ArgumentError with the error's name") do
  SPIStub.stub_spi_fail_open(PICO_ERROR_INVALID_ARG)
  message = assert_raises(ArgumentError) { spi }
  assert_equal "SPI0: setup failed (PICO_ERROR_INVALID_ARG)", message
  SPIStub.stub_spi_fail_device(PICO_ERROR_INVALID_ARG)
  assert_raises(ArgumentError) { spi }
end

test("setmode changes what is given and keeps the rest") do
  s = SPI.new(frequency: 2_000_000, mode: 1, sck_pin: 18, cs_pin: 4)
  assert_equal nil, s.setmode(first_bit: SPI::LSB_FIRST)
  assert_equal [0, 2_000_000, 1, 1, 4], device_args
  s.setmode(frequency: 500_000, mode: 2)
  assert_equal [0, 500_000, 2, 1, 4], device_args
end

test("a refused setmode keeps the settings that were in force") do
  s = SPI.new(frequency: 2_000_000, sck_pin: 18)
  SPIStub.stub_spi_fail_device(PICO_ERROR_INVALID_ARG)
  assert_raises(ArgumentError) { s.setmode(frequency: 0) }
  s.setmode(mode: 1)
  assert_equal [0, 2_000_000, 1, 0, -1], device_args
end

test("write packs Integers, Arrays and Strings into one transfer, low bytes only") do
  s = spi
  assert_equal nil, s.write(0x02, [0xee, 0x1ad], "\x00\xff".b, "é")
  assert_equal [0x02, 0xee, 0xad, 0x00, 0xff, 0xc3, 0xa9], sent
  assert_equal 0, SPIStub.stub_spi_rx_given, "what comes in is dropped"
end

test("write with nothing to send transfers nothing") do
  s = spi
  before = SPIStub.stub_spi_transfers
  s.write
  s.write([], "")
  assert_equal before, SPIStub.stub_spi_transfers
end

test("read clocks out zeros and answers what came in") do
  s = spi
  assert_equal "\xff\xff\xff".b, s.read(3)
  assert_equal [0, 0, 0], sent
  assert_equal 1, SPIStub.stub_spi_rx_given
  assert_equal "".b, s.read(0)
  assert_raises(ArgumentError) { s.read(-1) }
end

test("transfer answers a byte for each sent, the additional reads included") do
  s = spi
  assert_equal "\xfa\xff".b, s.transfer(0x05, 1)
  assert_equal [0x05, 0x00], sent
  assert_equal "\xfe\xfd".b, s.transfer([1, 2])
  assert_raises(ArgumentError) { s.transfer(0x05, -1) }
end

test("a failed transfer raises IOError with the error's name") do
  s = spi
  SPIStub.stub_spi_fail_transfer(PICO_ERROR_TIMEOUT)
  message = assert_raises(IOError) { s.write(1) }
  assert_equal "SPI0: transfer failed (PICO_ERROR_TIMEOUT)", message
  SPIStub.stub_spi_fail_transfer(PICO_ERROR_TIMEOUT)
  assert_raises(IOError) { s.read(2) }
end

finish
