require "task"
require "greeting"
require "greeting/format"

# A project whose packages live outside rpspinel: spin.toml declares
# greeting by path, and greeting declares shout (a dependency's own
# dependency). `rake build:all` builds it; it also runs on the emulator.
#
#   bundle exec rake sim PROJECT=test/path_deps/app
puts Greeting.hello("main")
puts Greeting::Format.box("boxed")
puts "sum from C: #{Greeting.sum(40, 2)}"
worker = Task.new(:worker)
worker.join
puts "worker exited with #{worker.value}"
