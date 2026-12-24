require "led"
require "task"

# Two Ruby programs at once, one on each core: this one blinks the
# board's own LED at a steady 5 Hz, while tasks/primes.rb counts primes flat out on core 0 and reports
# through a queue. The blinking keeps its pace, and each report shows how
# many blinks came while it was being computed. Nothing to wire.
#
#   bundle exec rake flash monitor PROJECT=examples/tasks
#   bundle exec rake sim PROJECT=examples/tasks
reports = Task::Queue.new(:reports)
start = Process.clock_gettime(Process::CLOCK_MONOTONIC)

primes = Task.new(:primes, core: 0)
puts "main started #{primes.inspect}"

blinks = 0
while primes.alive? || !reports.empty?
  LED.on
  sleep 0.1
  LED.off
  sleep 0.1
  blinks += 1
  # whatever has come in meanwhile, without waiting
  while (line = reports.pop(timeout: 0))
    ms = ((Process.clock_gettime(Process::CLOCK_MONOTONIC) - start) * 1000).round
    puts "#{ms} ms, #{blinks} blinks on core #{Task.core}: #{line}"
  end
end
puts "primes ended with status #{primes.value}"
