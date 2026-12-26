# The Ruby side of the pulse_counter package over
# packages/pulse_counter/ports/host/pulse_counter.c, which has four counters.
require "pulse_counter"
require_relative "support/assert"

module PulseCounterStub
  ffi_func :stub_pulse_counter_turn, [:int, :int], :void
  ffi_func :stub_pulse_counter_fail_open, [], :void
  ffi_func :stub_pulse_counter_open_arg, [:int], :int
end

def setup_args = (0..3).map { |i| PulseCounterStub.stub_pulse_counter_open_arg(i) }

test("setup passes the pins, a 1000 ns glitch filter and the pull-ups by default") do
  counter = PulseCounter.new(5, 6)
  assert_equal [5, 6, 1000, 1], setup_args
  assert_equal [5, 6], [counter.pin_a, counter.pin_b]
  PulseCounter.new(7, 8, glitch_ns: 0, pull_up: false)
  assert_equal [7, 8, 0, 0], setup_args
end

test("a refused counter raises ArgumentError with the C side's reason") do
  PulseCounterStub.stub_pulse_counter_fail_open
  message = assert_raises(ArgumentError) { PulseCounter.new(5, 7) }
  assert_equal "PulseCounter(GPIO5, GPIO7): the pins must be side by side", message
end

test("count follows the counter, signed, and clear sets it back to 0") do
  counter = PulseCounter.new(1, 2)
  assert_equal 0, counter.count
  # the first test holds counters 0 and 1
  PulseCounterStub.stub_pulse_counter_turn(2, 25_000)
  assert_equal 25_000, counter.count
  PulseCounterStub.stub_pulse_counter_turn(2, -30_000)
  assert_equal(-5_000, counter.count)
  assert_equal nil, counter.clear
  assert_equal 0, counter.count
end

test("a counter past the last raises ArgumentError") do
  PulseCounter.new(3, 4)
  message = assert_raises(ArgumentError) { PulseCounter.new(9, 10) }
  assert_equal "PulseCounter(GPIO9, GPIO10): every counter is taken", message
end

finish
