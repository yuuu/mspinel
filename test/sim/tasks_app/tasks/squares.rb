require "task"

requests = Task::Queue.new(:requests)
answers = Task::Queue.new(:answers, 2)
raise "on core #{Task.core}" unless Task.core == 1

while (n = requests.pop) != "stop"
  answers << "#{n}^2 = #{n.to_i**2}"
end
exit 3
