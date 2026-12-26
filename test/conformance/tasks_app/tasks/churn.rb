# Garbage on one core while the others work
def work(rounds)
  sum = 0
  rounds.times { |i| sum += "#{i},#{i + 1}".split(",").map(&:to_i).sum }
  sum
end
exit(work(3000) == 3000 * 3000 ? 0 : 1)
