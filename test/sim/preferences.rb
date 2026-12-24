# Preferences: a value written is read back, a missing one is nil, a deleted one is
# gone, and names past 15 characters are refused. Filling the log several
# times over keeps the values in force.
require "preferences"

store = Preferences.new("rpspinel_test")
store.delete("greeting")
p store["greeting"]
store["greeting"] = "hello, flash"
p store["greeting"]
store["greeting"] = "overwritten"
p store["greeting"]
p Preferences.new("rpspinel_test")["greeting"]
store.delete("greeting")
p store["greeting"]
store.delete("greeting")
puts "deleting twice is fine"
begin
  store["a_key_much_too_long"] = "x"
rescue ArgumentError => e
  puts "ArgumentError: #{e.message}"
end
begin
  Preferences.new("a_namespace_too_long")
rescue ArgumentError => e
  puts "ArgumentError: #{e.message}"
end

40.times { |i| store["counter"] = "#{i}:" + "." * 900 }
store["kept"] = "from before"
40.times { |i| store["counter"] = "#{i}:" + "." * 900 }
p store["counter"].byteslice(0, 5)
p store["kept"]
