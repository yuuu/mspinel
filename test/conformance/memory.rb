# The memory package reads the heap, the Ruby task's stack and Spinel's
# GC counters; the values vary, so only their shape and sense are checked.
require "memory"

heap = Memory.heap
puts heap.keys.inspect
puts(heap.values.all? { |v| v.is_a?(Integer) && v >= 0 })
stack = Memory.stack
puts stack.keys.inspect
puts(stack.values.all? { |v| v.is_a?(Integer) && v > 0 })
gc = Memory.gc
puts gc.keys.inspect
puts heap[:used] + heap[:free] <= heap[:total]
puts heap[:total] > 200 * 1024
puts Memory.heap(:internal)[:total] > 200 * 1024
begin
  Memory.heap(:flash)
rescue ArgumentError => e
  puts "ArgumentError: #{e.message}"
end
puts Memory.report.lines.map { |l| l.split.first }.inspect
kept = "x" * 50_000
puts Memory.heap[:free] < heap[:free] - 40_000 && kept.size == 50_000
