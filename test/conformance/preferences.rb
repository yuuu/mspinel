# Preferences: a value written is read back, a missing one is nil, a deleted one is
# gone, and names past 15 bytes are refused. Writing many times over what
# the flash holds keeps the values in force, and a full one loses none.
require "preferences"

store = Preferences.new("mspinel_test")
store.delete("greeting")
p store["greeting"]
store["greeting"] = "hello, flash"
p store["greeting"]
store["greeting"] = "overwritten"
p store["greeting"]
p Preferences.new("mspinel_test")["greeting"]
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
["かきくけこさ", ""].each do |key|
  store[key] = "x"
rescue ArgumentError => e
  puts "ArgumentError: #{e.message}"
end
store["かきくけこ"] = "日本語"
p store["かきくけこ"]

40.times { |i| store["counter"] = "#{i}:" + "." * 900 }
store["kept"] = "from before"
40.times { |i| store["counter"] = "#{i}:" + "." * 900 }
p store["counter"].byteslice(0, 5)
p store["kept"]

store["longest"] = "y" * 1023
p store["longest"].size
begin
  store["longest"] = "z" * 1024
rescue IOError => e
  puts "IOError: #{e.message}"
end
p store["longest"][0]

written = 0
begin
  40.times do |i|
    store["fill#{i}"] = "#{i}:" + "." * 1000
    written += 1
  end
rescue IOError
  puts "full: #{written > 8 && written < 40}"
end
puts "none lost: #{(0...written).all? { |i| store["fill#{i}"].to_i == i }}, #{store["kept"]}"
written.times { |i| store.delete("fill#{i}") }
store["after"] = "room again"
p store["after"]
