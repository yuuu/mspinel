# UART, after the UART class of the mruby / mruby/c peripheral
# interface guide (github.com/mruby/microcontroller-peripheral-interface-guide):
# a port set up with a baud rate, frame format and pins, written and read
# as Strings of bytes. The C half is each port's (include/mspinel_uart.h,
# ports/).
#
# Unit 0 is the console: a UART.new(0) applies the settings it is given to
# it, the 9600 baud default among them, and takes over what comes in.
module MspinelUART
  ffi_const :MSPINEL_UART_NONE, 0
  ffi_const :MSPINEL_UART_EVEN, 1
  ffi_const :MSPINEL_UART_ODD, 2
  ffi_const :MSPINEL_UART_RTSCTS, 3
  ffi_func :mspinel_uart_port_count, [], :int
  ffi_func :mspinel_uart_open, [:int], :int
  ffi_func :mspinel_uart_config, [:int, :int, :int, :int, :int, :int], :int
  ffi_func :mspinel_uart_set_pin, [:int, :int, :int, :int, :int], :int
  ffi_func :mspinel_uart_write, [:int, :str, :int], :int
  ffi_func :mspinel_uart_read, [:int, :ptr, :int], :int
  ffi_func :mspinel_uart_available, [:int], :int
  ffi_func :mspinel_uart_flush, [:int], :int
  ffi_func :mspinel_uart_clear_rx, [:int], :int
  ffi_func :mspinel_uart_send_break, [:int, :int], :int
  ffi_func :mspinel_err_name, [:int], :str
end

class UART
  # parity (NONE, EVEN, ODD) and flow control (NONE, RTSCTS)
  NONE = MspinelUART::MSPINEL_UART_NONE
  EVEN = MspinelUART::MSPINEL_UART_EVEN
  ODD = MspinelUART::MSPINEL_UART_ODD
  RTSCTS = MspinelUART::MSPINEL_UART_RTSCTS

  attr_reader :unit #: Integer

  # UART.new(1, baudrate: 115200, txd_pin: 4, rxd_pin: 5). The unit is
  # given either way, positionally or as unit:; a pin left out stays as it
  # is. An RP2350 wires each unit to pins of its own: GPIO0-3, 12-19 and
  # 28-29 are unit 0's, GPIO4-11 and 20-27 unit 1's, and of each four the
  # first is TXD, then RXD, CTS and RTS; the last two can be TXD and RXD
  # instead. An ESP32 takes any pins.
  #: (?Integer?, ?unit: Integer?, ?baudrate: Integer, ?baud: Integer?, ?data_bits: Integer,
  #   ?stop_bits: Integer, ?parity: Integer, ?flow_control: Integer, ?txd_pin: Integer?,
  #   ?rxd_pin: Integer?, ?rts_pin: Integer?, ?cts_pin: Integer?) -> void
  def initialize(id = nil, unit: nil, baudrate: 9600, baud: nil, data_bits: 8,
                 stop_bits: 1, parity: NONE, flow_control: NONE,
                 txd_pin: nil, rxd_pin: nil, rts_pin: nil, cts_pin: nil)
    @unit = unit || id
    raise ArgumentError, "UART: no unit given" if @unit.nil?
    if @unit < 0 || @unit >= MspinelUART.mspinel_uart_port_count
      raise ArgumentError, "UART#{@unit}: no such unit"
    end
    check(MspinelUART.mspinel_uart_open(@unit), "setup")
    @rx = "".b
    configure(baud || baudrate, data_bits, stop_bits, parity, flow_control)
    set_pins(txd_pin, rxd_pin, rts_pin, cts_pin)
  end

  # Changes the settings given, as the constructor takes them; the others
  # stay.
  #: (?baudrate: Integer?, ?baud: Integer?, ?data_bits: Integer?, ?stop_bits: Integer?,
  #   ?parity: Integer?, ?flow_control: Integer?, ?txd_pin: Integer?, ?rxd_pin: Integer?,
  #   ?rts_pin: Integer?, ?cts_pin: Integer?) -> nil
  def setmode(baudrate: nil, baud: nil, data_bits: nil, stop_bits: nil,
              parity: nil, flow_control: nil,
              txd_pin: nil, rxd_pin: nil, rts_pin: nil, cts_pin: nil)
    configure(baud || baudrate || @baudrate, data_bits || @data_bits,
              stop_bits || @stop_bits, parity || @parity, flow_control || @flow_control)
    set_pins(txd_pin, rxd_pin, rts_pin, cts_pin)
    nil
  end

  # Waits until read_bytes bytes have come.
  #: (Integer) -> String
  def read(read_bytes)
    raise ArgumentError, "negative length #{read_bytes} given" if read_bytes < 0
    fill(read_bytes - @rx.bytesize) if @rx.bytesize < read_bytes
    take(read_bytes)
  end

  # Returns once the bytes are in the hardware FIFO (32 bytes on an
  # RP2350, 128 on an ESP32), not necessarily on the line yet; answers
  # their count.
  #: (top) -> Integer
  def write(string)
    data = string.to_s
    return 0 if data.bytesize == 0
    sent = MspinelUART.mspinel_uart_write(@unit, data, data.bytesize)
    raise IOError, "UART#{@unit}: write failed" if sent < 0
    sent
  end

  # A line up to and including "\n", waiting until one has come.
  #: () -> String
  def gets
    loop do
      i = @rx.index("\n")
      return take(i + 1) unless i.nil?
      waiting = MspinelUART.mspinel_uart_available(@unit)
      fill(waiting > 0 ? waiting : 1)
    end
  end

  # Sends string and "\n", unless string ends with one already.
  #: (?top) -> nil
  def puts(string = "")
    s = string.to_s
    write(s.end_with?("\n") ? s : s + "\n")
    nil
  end

  #: () -> Integer
  def bytes_available
    drain
    @rx.bytesize
  end

  # Always 0: there is no TX buffer in software (see write), which is what
  # the guide answers for a device without one.
  #: () -> Integer
  def bytes_to_write = 0

  #: () -> bool
  def can_read_line
    drain
    !@rx.index("\n").nil?
  end

  # Waits until everything queued has gone out on the line.
  #: () -> self
  def flush
    check(MspinelUART.mspinel_uart_flush(@unit), "flush")
    self
  end

  #: () -> nil
  def clear_rx_buffer
    check(MspinelUART.mspinel_uart_clear_rx(@unit), "clear_rx_buffer")
    @rx = "".b
    nil
  end

  # Holds TXD low for time seconds once what is queued has gone out; by
  # default for 13 bit times, the shortest break LIN accepts.
  #: (?top) -> nil
  def send_break(time = nil)
    seconds = time.nil? ? 13.0 / @baudrate : time.to_f
    us = (seconds * 1_000_000).round
    us = 1 if us < 1
    check(MspinelUART.mspinel_uart_send_break(@unit, us), "send_break")
    nil
  end

  private

  def check(err, what)
    return if err == 0
    raise ArgumentError, "UART#{@unit}: #{what} failed (#{MspinelUART.mspinel_err_name(err)})"
  end

  # The settings are kept once the C side has taken them.
  def configure(baudrate, data_bits, stop_bits, parity, flow_control)
    check(MspinelUART.mspinel_uart_config(@unit, baudrate, data_bits, stop_bits,
                                          parity, flow_control), "setup")
    @baudrate = baudrate
    @data_bits = data_bits
    @stop_bits = stop_bits
    @parity = parity
    @flow_control = flow_control
  end

  def set_pins(txd, rxd, rts, cts)
    return if txd.nil? && rxd.nil? && rts.nil? && cts.nil?
    check(MspinelUART.mspinel_uart_set_pin(@unit, txd || -1, rxd || -1, rts || -1, cts || -1),
          "setting the pins")
  end

  # Waits for count more bytes and keeps them.
  def fill(count)
    buf = IO::Buffer.new(count)
    got = MspinelUART.mspinel_uart_read(@unit, buf, count)
    raise IOError, "UART#{@unit}: read failed" if got < 0
    @rx = @rx + buf.get_string(0, got)
  end

  # Keeps whatever the driver holds, without waiting.
  def drain
    waiting = MspinelUART.mspinel_uart_available(@unit)
    fill(waiting) if waiting > 0
  end

  def take(count)
    s = @rx.byteslice(0, count)
    @rx = @rx.byteslice(count, @rx.bytesize - count)
    s
  end
end
