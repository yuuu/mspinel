# exit runs the at_exit handlers, last registered first, and ends with the
# status it is given (vm/vm.c's exit).
at_exit { puts "first registered, runs last" }
at_exit { puts "second registered, runs first" }
puts "exiting"
exit 0
puts "not reached" # rubocop:disable Lint/UnreachableCode
