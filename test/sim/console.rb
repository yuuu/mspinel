# The console's input: a line that waits for its end, and a CR LF as "\n".
# sim: -input-file %{dir}/devices/console.input -input-at 50ms
print "name? "
name = gets
p name
print "number? "
puts gets.to_i + 1
print "a prompt with no newline, then a sleep"
sleep 0.01
puts
$stdout.write("written ", "out\n")
warn "to stderr"
