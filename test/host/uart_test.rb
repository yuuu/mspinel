# The Ruby side of the uart package over packages/uart/ports/host/uart.c:
# the settings it hands the C functions, and what it keeps of what comes in.
require "uart"
require_relative "support/assert"

module UARTStub
  ffi_func :stub_uart_receive, [:str, :int], :void
  ffi_func :stub_uart_fail_config, [:int], :void
  ffi_func :stub_uart_fail_write, [:int], :void
  ffi_func :stub_uart_config_arg, [:int], :int
  ffi_func :stub_uart_pin_arg, [:int], :int
  ffi_func :stub_uart_break_us, [], :int
  ffi_func :stub_uart_sent_len, [], :int
  ffi_func :stub_uart_sent_byte, [:int], :int
end

PICO_ERROR_INVALID_ARG = -5

def config_args = (0..5).map { |i| UARTStub.stub_uart_config_arg(i) }
def pin_args = (0..4).map { |i| UARTStub.stub_uart_pin_arg(i) }
def sent = (0...UARTStub.stub_uart_sent_len).map { |i| UARTStub.stub_uart_sent_byte(i).chr }.join
def receive(data) = UARTStub.stub_uart_receive(data, data.bytesize)

def uart
  u = UART.new(1, txd_pin: 4, rxd_pin: 5)
  u.clear_rx_buffer
  u
end

test("defaults: 9600 baud, 8 data bits, 1 stop bit, no parity, no flow control") do
  assert_equal 1, UART.new(1, txd_pin: 4, rxd_pin: 5).unit
  assert_equal [1, 9600, 8, 1, 0, 0], config_args
  assert_equal [1, 4, 5, -1, -1], pin_args
end

test("the settings given reach the C side") do
  UART.new(unit: 0, baud: 115_200, data_bits: 7, stop_bits: 2, parity: UART::ODD,
           flow_control: UART::RTSCTS, rts_pin: 3, cts_pin: 2)
  assert_equal [0, 115_200, 7, 2, 2, 3], config_args
  assert_equal [0, -1, -1, 3, 2], pin_args
end

test("no unit, or one the chip lacks, raises") do
  assert_equal "UART: no unit given", assert_raises(ArgumentError) { UART.new }
  assert_equal "UART2: no such unit", assert_raises(ArgumentError) { UART.new(2) }
  assert_raises(ArgumentError) { UART.new(-1) }
end

test("setmode changes what is given, and a refused one nothing") do
  u = UART.new(1, baudrate: 19_200, parity: UART::EVEN)
  u.setmode(stop_bits: 2)
  assert_equal [1, 19_200, 8, 2, 1, 0], config_args
  UARTStub.stub_uart_fail_config(PICO_ERROR_INVALID_ARG)
  message = assert_raises(ArgumentError) { u.setmode(baudrate: 0) }
  assert_equal "UART1: setup failed (PICO_ERROR_INVALID_ARG)", message
  u.setmode(data_bits: 7)
  assert_equal [1, 19_200, 7, 2, 1, 0], config_args
end

test("write answers the bytes sent, and puts ends a line once") do
  u = uart
  assert_equal 3, u.write("a\0b")
  assert_equal 0, u.write("")
  u.puts "c"
  u.puts "d\n"
  u.puts
  assert_equal "a\0bc\nd\n\n", sent
  UARTStub.stub_uart_fail_write(PICO_ERROR_INVALID_ARG)
  assert_equal "UART1: write failed", assert_raises(IOError) { u.write("x") }
end

test("gets answers a line and keeps the rest for the reads after it") do
  u = uart
  receive("one\ntwo\nthr")
  assert_equal "one\n", u.gets
  assert_equal 7, u.bytes_available
  assert u.can_read_line
  assert_equal "tw", u.read(2)
  assert_equal "o\n", u.gets
  assert !u.can_read_line
  receive("ee")
  assert_equal "three", u.read(5)
  assert_equal 0, u.bytes_available
end

test("read takes any byte, and no negative length") do
  u = uart
  receive("\x00\xff\x0a".b)
  assert_equal "\x00\xff\x0a".b, u.read(3)
  assert_equal "", u.read(0)
  assert_raises(ArgumentError) { u.read(-1) }
  assert_equal "UART1: read failed", assert_raises(IOError) { u.read(1) }
end

test("clear_rx_buffer drops what was kept too") do
  u = uart
  receive("a\nb")
  u.gets
  u.clear_rx_buffer
  assert_equal 0, u.bytes_available
end

test("a break is 13 bit times unless given") do
  u = uart
  u.send_break
  assert_equal 1354, UARTStub.stub_uart_break_us
  u.send_break(0.01)
  assert_equal 10_000, UARTStub.stub_uart_break_us
end

finish
