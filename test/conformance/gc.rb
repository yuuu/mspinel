# More garbage than the heap holds several times over, and an Array that
# lives through it.
def churn(rounds)
  kept = []
  rounds.times do |i|
    s = "string number #{i} " * 4
    kept << s if i % 200 == 0
    h = { "i" => i, "s" => s.upcase, "a" => [i] * 10 }
    raise "lost" unless h["s"].start_with?("STRING NUMBER #{i} ") && h["a"].sum == i * 10
  end
  kept
end

kept = churn(6000)
p kept.size
p(kept.each_with_index.all? { |s, i| s == "string number #{i * 200} " * 4 })
p GC.count > 3
