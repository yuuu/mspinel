# Preferences outlive Machine.reset; the output is that of the second run.
require "machine"
require "preferences"

store = Preferences.new("boots")
if store["count"].nil?
  store["count"] = "1"
  Machine.reset
end
puts "started again after #{store["count"]}"
puts "id: #{Machine.unique_id.size} digits"
