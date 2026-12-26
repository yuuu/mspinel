# Runs the programs of test/conformance/ (what every port must pass) and
# test/sim/ (the RP2350's) on the emulated chip (rp2350sim) and compares
# each one's output with its snapshot, <test>.expected. `rake test:sim`
# runs it in the container; see README.md.
#
#   ruby tools/sim_test.rb [--regen] [--timeout SECONDS] [--board BOARD] [test/sim/x.rb ...]
#
# A test is a program, test/sim/<name>.rb, or a directory with a main.rb
# (and tasks/, as a project has), test/sim/<name>/. Each is the entry point
# of a firmware of its own (-DMSPINEL_MAIN). A few builders, each with a
# directory under build-test/ in which only the program is compiled again,
# take one test after another; what is built runs at once, as many as there
# are CPUs.
#
# A line "# sim: <arguments>" in a program adds arguments to rp2350sim's:
# the devices on its buses, the console's input. %{dir} is test/sim.
#
# The firmware prints a line before the program starts and one with its exit
# status after it ends (MSPINEL_TEST_MARKERS, core/vm/vms.c). A
# test passes when the program exits with 0 (or the status a line
# "# exit: <n>" names) and what it wrote to stdout and stderr, since the
# chip last started, equals the snapshot (the lines tasks end
# with left out). It fails on a build error, another
# status or output, a panic and a timeout (of the wall's clock). --regen
# writes the output as the snapshot instead of comparing.
require "etc"
require "fileutils"
require "open3"
require "optparse"
require "shellwords"
require "tmpdir"

# whatever the locale: the container has none
Encoding.default_external = Encoding::UTF_8

PROJECT = File.expand_path("..", __dir__)
TEST_DIR = File.join(PROJECT, "test", "sim")
TEST_DIRS = [File.join(PROJECT, "test", "conformance"), TEST_DIR].freeze
BUILD_DIR = File.join(PROJECT, "build-test")
BUILDERS = (Etc.nprocessors / 3).clamp(1, 4)
LOG_DIR = File.join(BUILD_DIR, "logs")

BEGIN_MARKER = "=== rpspinel test begin ===\n"
END_TEXT = "=== rpspinel test end, status "
END_RE = /\n#{Regexp.escape(END_TEXT)}(-?\d+)\n/
PANIC_RE = /^\*\*\* PANIC \*\*\*/
SIM_SECONDS = 120 # of the chip's own time, at the most

options = { regen: false, timeout: 60, board: "pico2" }
OptionParser.new do |o|
  o.banner = "usage: ruby tools/sim_test.rb [options] [test/sim/x.rb ...]"
  o.on("--regen", "write the outputs as the snapshots") { options[:regen] = true }
  o.on("--timeout SECONDS", Integer, "per test (#{options[:timeout]})") { |v| options[:timeout] = v }
  o.on("--board BOARD", "the board to build for (#{options[:board]})") { |v| options[:board] = v }
end.parse!

# a test's entry point by the path given: the .rb, or the directory's main.rb
def entry_of(path)
  full = File.expand_path(path, PROJECT)
  full = File.join(full, "main.rb") if File.directory?(full)
  File.file?(full) or abort "#{path}: not found"
  full
end

def name_of(entry)
  File.basename(entry) == "main.rb" ? File.basename(File.dirname(entry)) : File.basename(entry, ".rb")
end

def expected_of(entry)
  File.basename(entry) == "main.rb" ? "#{File.dirname(entry)}.expected" : "#{entry}.expected"
end

def directive(entry, word)
  File.foreach(entry).filter_map { |l| l[/^# #{word}: (.*)$/, 1] }.join(" ")
end

# Builds in dir; answers nil, or the end of the log of a build that failed.
def build(entry, board, elf, dir)
  log = +""
  # ccache's settings are the caller's (the Rakefile's container)
  commands = [["cmake", "-S", File.join(PROJECT, "ports", "pico-sdk"), "-B", dir, "-G", "Ninja", "-DCMAKE_C_COMPILER_LAUNCHER=ccache",
               "-DMSPINEL_BOARD=#{board}", "-DMSPINEL_MAIN=#{entry}", "-DMSPINEL_DEPS=",
               "-DMSPINEL_TEST_MARKERS=ON", "-DMSPINEL_USB_CONSOLE=OFF"],
              ["ninja", "-C", dir, "-j", ((Etc.nprocessors / BUILDERS) + 1).to_s, "main/rpspinel.elf"]]
  ok = commands.all? do |cmd|
    out, status = Open3.capture2e(*cmd)
    log << out
    status.success?
  end
  File.write(File.join(LOG_DIR, "#{name_of(entry)}.build.log"), log)
  return log.lines.grep_v(/^\s*: && |^\[/).last(15).join unless ok

  FileUtils.cp(File.join(dir, "main", "rpspinel.elf"), elf)
  nil
end

# Answers [console text, rp2350sim's own messages].
def run(entry, elf, timeout)
  args = format(directive(entry, "sim"), dir: TEST_DIR).shellsplit
  out, err, = Open3.capture3("rp2350sim", "-fw", elf, "-seconds", SIM_SECONDS.to_s, "-hang-cycles", "0", "-quiet",
                             "-expect", END_TEXT, "-stop-on-expect", "-wall-timeout", "#{timeout}s", *args,
                             stdin_data: "")
  out = out.gsub("\r\n", "\n")
  File.write(File.join(LOG_DIR, "#{name_of(entry)}.log"), out + err)
  [out, err]
end

# The line a task's program ends with: its figures change with the build, and
# where it falls among the others' lines with the timing
TASK_END_RE = /^\[\w+\] spinel_main returned .*\n/

# What the program wrote since the chip last started, and its status
def program_output(text)
  start = text.rindex(BEGIN_MARKER) or return [nil, nil]
  body = text[(start + BEGIN_MARKER.size)..].gsub(TASK_END_RE, "")
  m = END_RE.match(body)
  m ? [body[0...m.begin(0)], Integer(m[1])] : [body, nil]
end

def diff(expected_file, actual)
  Dir.mktmpdir do |dir|
    actual_file = File.join(dir, "actual")
    File.write(actual_file, actual)
    `diff -u --label expected --label actual #{expected_file.shellescape} #{actual_file.shellescape}`
  end
end

# [passed, report] of a test that was built
def check(entry, elf, options)
  text, err = run(entry, elf, options[:timeout])
  text = text.scrub
  output, status = program_output(text)
  wanted = directive(entry, "exit").then { |s| s.empty? ? 0 : Integer(s) }
  expected_file = expected_of(entry)
  return [false, "a panic\n#{text.lines.last(15).join}"] if text.match?(PANIC_RE)
  return [false, "it never started\n#{text}#{err}"] if output.nil?
  return [false, "it did not end in time\n#{output}#{err}"] if status.nil?
  return [false, "exit status #{status}\n#{output}"] if status != wanted

  if options[:regen]
    File.write(expected_file, output)
    [true, "snapshot written"]
  elsif !File.exist?(expected_file)
    [false, "no snapshot (#{File.basename(expected_file)}); run with REGEN=1\n#{output}"]
  elsif File.read(expected_file) != output
    [false, "the output differs\n#{diff(expected_file, output)}"]
  else
    [true, nil]
  end
end

entries = (ARGV.empty? ? TEST_DIRS.flat_map { |d| Dir[File.join(d, "*.rb"), File.join(d, "*", "main.rb")] } : ARGV).map { |f| entry_of(f) }.sort
abort "no tests" if entries.empty?
FileUtils.mkdir_p(LOG_DIR)

$stdout.sync = true
built = Queue.new
results = {}
started = Process.clock_gettime(Process::CLOCK_MONOTONIC)
lock = Mutex.new
report = lambda do |entry, ok, text|
  lock.synchronize do
    results[entry] = ok
    head, *rest = text.to_s.lines(chomp: true)
    puts "#{ok ? "PASS" : "FAIL"} #{name_of(entry)}#{" (#{head})" if head}"
    rest.each { |l| puts "    #{l}" }
  end
end
runners = Array.new([Etc.nprocessors, entries.size].min) do
  Thread.new do
    while (entry, elf = built.pop)
      ok, text = begin
        check(entry, elf, options)
      rescue StandardError => e
        [false, "#{e.class}: #{e.message}"]
      end
      report.call(entry, ok, text)
    end
  end
end
waiting = Queue.new(entries).close
builders = Array.new([BUILDERS, entries.size].min) do |i|
  Thread.new do
    while (entry = waiting.pop)
      elf = File.join(BUILD_DIR, "#{name_of(entry)}.elf")
      failed = build(entry, options[:board], elf, File.join(BUILD_DIR, "#{options[:board]}-#{i}"))
      failed ? report.call(entry, false, "build\n#{failed}") : built << [entry, elf]
    end
  end
end
builders.each(&:join)
built.close
runners.each(&:join)

failed = entries.reject { |e| results[e] }
puts "#{entries.size} tests, #{failed.size} failed (#{(Process.clock_gettime(Process::CLOCK_MONOTONIC) - started).round} s)"
exit(failed.empty? ? 0 : 1)
