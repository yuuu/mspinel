# Three programs at once: the queues between them, both cores, and the
# collector of each on the one heap.
require "task"

p Task.list
p Task.current
requests = Task::Queue.new(:requests)
answers = Task::Queue.new(:answers, 2)
squares = Task.new(:squares, core: 1)
churn = Task.new(:churn)

(1..5).each { |n| requests << n.to_s }
p((1..5).map { answers.pop })
requests << "stop"
p squares.join.equal?(squares)
p squares.value
p squares.alive?
p churn.value
p answers.pop(timeout: 0.01)

[-> { Task.new(:squares) }, -> { Task.new(:nobody) }].each do |f|
  f.call
rescue ArgumentError => e
  puts "ArgumentError: #{e.message}"
end
