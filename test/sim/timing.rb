# Kernel#sleep and Machine.sleep block the task on a timer alarm
# (port/sp_pico.c's nanosleep).
require "machine"

def elapsed
  t = Process.clock_gettime(Process::CLOCK_MONOTONIC)
  yield
  Process.clock_gettime(Process::CLOCK_MONOTONIC) - t
end

d = elapsed { sleep 0.05 }
puts "sleep 0.05: #{d >= 0.05 && d < 0.051}"
d = elapsed { Machine.sleep(0.02) }
puts "Machine.sleep 0.02: #{d >= 0.02 && d < 0.021}"
puts "Machine.sleep answers #{Machine.sleep(0.5)}"
begin
  Machine.sleep(-1)
rescue ArgumentError => e
  puts "ArgumentError: #{e.message}"
end
puts "id: #{Machine.unique_id.size} digits"
