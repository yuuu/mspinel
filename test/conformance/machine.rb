# Kernel#sleep and Machine.sleep wait at least as long as asked, and not
# much longer; the board has a number of its own, the same each time.
require "machine"

def elapsed
  t = Process.clock_gettime(Process::CLOCK_MONOTONIC)
  yield
  Process.clock_gettime(Process::CLOCK_MONOTONIC) - t
end

d = elapsed { sleep 0.05 }
puts "sleep 0.05: #{d >= 0.05 && d < 1}"
d = elapsed { Machine.sleep(0.02) }
puts "Machine.sleep 0.02: #{d >= 0.02 && d < 1}"
puts "Machine.sleep answers #{Machine.sleep(0.5)}"
begin
  Machine.sleep(-1)
rescue ArgumentError => e
  puts "ArgumentError: #{e.message}"
end

id = Machine.unique_id
puts "id: #{id.size >= 12 && id.bytes.all? { |b| (b >= 48 && b <= 57) || (b >= 65 && b <= 70) }}, the same again: #{id == Machine.unique_id}"
