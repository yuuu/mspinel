# Runs programs on the ESP32-S3 that QEMU emulates and compares each one's
# output with its snapshot, <test>.expected: test/conformance/, which every
# port must pass with the same snapshots (tools/sim_test.rb runs it on the
# RP2350), and test/esp-idf/. `rake test:sim
# BOARD=xiao_esp32s3` runs it in ESP-IDF's image.
#
#   ruby tools/qemu_test.rb [--regen] [--board BOARD] [test/conformance/x.rb ...]
#
# Each test is the entry point (-DMSPINEL_MAIN) of a firmware of its own,
# built in one of a few directories under build-test/ and run as soon as it
# is built. A test passes when the program exits with 0 (or the status a line
# "# exit: <n>" names) and its output equals the snapshot, less ESP-IDF's
# log lines and the ones tasks end with. Of a program that restarts the chip
# the last run counts. A line "# beside: <script>" names a Ruby program, by its
# path from the test's directory, that runs next to QEMU (a server, which the
# test reaches at 10.0.2.2) from its first line of output on.
require "etc"
require "fileutils"
require "open3"

# whatever the locale: the container has none
Encoding.default_external = Encoding::UTF_8

PROJECT = File.expand_path("..", __dir__)
PORT = File.join(PROJECT, "ports", "esp-idf")
BUILD_DIR = File.join(PROJECT, "build-test")
LOG_DIR = File.join(BUILD_DIR, "logs-esp")
BUILDERS = (Etc.nprocessors / 4).clamp(1, 3)
RUN_SECONDS = 90

BEGIN_MARKER = "=== rpspinel test begin ===\n"
END_RE = /\n=== rpspinel test end, status (-?\d+)\n/
CRASH_RE = /Guru Meditation Error|abort\(\) was called|Rebooting\.\.\.|Stack canary watchpoint|assert failed/
LOG_LINE_RE = /^(?:\e\[[0-9;]*m)?[EWIDV] \(\d+\) [^:]*: .*\n/
TASK_END_RE = /^\[\w+\] spinel_main returned .*\n/

# the chip's revision, 0.3, which ESP-IDF's own `idf.py qemu` gives it
EFUSE = ("\0" * 38 + "\x0c").ljust(1024, "\0")

regen = ARGV.delete("--regen")
at = ARGV.index("--board")
TEST_BOARD = at ? ARGV.slice!(at, 2).last : "xiao_esp32s3"
globs = %w[conformance esp-idf].flat_map { |d| [File.join(PROJECT, "test", d, "*.rb"), File.join(PROJECT, "test", d, "*", "main.rb")] }
entries = (ARGV.empty? ? Dir[*globs] : ARGV).map do |path|
  full = File.expand_path(path, PROJECT)
  full = File.join(full, "main.rb") if File.directory?(full)
  File.file?(full) or abort "#{path}: not found"
  full
end.sort

def app?(entry) = File.basename(entry) == "main.rb"
def name_of(entry) = app?(entry) ? File.basename(File.dirname(entry)) : File.basename(entry, ".rb")
def expected_of(entry) = app?(entry) ? "#{File.dirname(entry)}.expected" : "#{entry}.expected"

# Builds entry in dir and makes its flash image; nil, or the log's end.
def build(entry, dir, image)
  defaults = %w[sdkconfig.defaults sdkconfig.test].map { |f| File.join(PORT, f) }.join(";")
  log, status = Open3.capture2e("idf.py", "-C", PORT, "-B", dir, "-DSDKCONFIG=#{File.join(dir, "sdkconfig")}",
                                "-DSDKCONFIG_DEFAULTS=#{defaults}", "-DIDF_TARGET=esp32s3",
                                "-DMSPINEL_BOARD=#{TEST_BOARD}", "-DMSPINEL_MAIN=#{entry}", "-DMSPINEL_DEPS=", "build")
  if status.success?
    out, status = Open3.capture2e("python", "-m", "esptool", "--chip", "esp32s3", "merge-bin", "-o", image,
                                  "--pad-to-size", "2MB", "@flash_args", chdir: dir)
    log << out
  end
  File.write(File.join(LOG_DIR, "#{name_of(entry)}.build.log"), log)
  status.success? ? nil : log.lines.grep_v(/^\[\d+\//).last(20).join
end

def now = Process.clock_gettime(Process::CLOCK_MONOTONIC)

# The console's text until the program ended, crashed or ran out of time
def run(entry, image)
  efuse = "#{image}.efuse"
  File.binwrite(efuse, EFUSE)
  text = String.new(encoding: Encoding::BINARY)
  Open3.popen2e("qemu-system-xtensa", "-M", "esp32s3", "-m", "8M", "-nographic",
                "-drive", "file=#{image},if=mtd,format=raw", "-drive", "file=#{efuse},if=none,format=raw,id=efuse",
                "-global", "driver=nvram.esp32s3.efuse,property=drive,value=efuse",
                "-global", "driver=timer.esp32s3.timg,property=wdt_disable,value=true",
                "-nic", "user,model=open_eth", "-serial", "mon:stdio") do |stdin, out, wait|
    stdin.sync = true
    deadline = now + RUN_SECONDS
    while (left = deadline - now).positive?
      next unless out.wait_readable(left)

      chunk = out.read_nonblock(4096, exception: false)
      break if chunk.nil?

      text << chunk.b unless chunk == :wait_readable
      break if text.delete("\r").match?(Regexp.union(END_RE, CRASH_RE))
    end
    Process.kill("KILL", wait.pid)
  end
  text = text.force_encoding(Encoding::UTF_8).scrub.gsub("\r\n", "\n")
  File.write(File.join(LOG_DIR, "#{name_of(entry)}.log"), text)
  text
end

# Runs the script entry names next to the block
def beside(entry)
  script = File.read(entry)[/^# beside: (\S+)$/, 1] or return yield
  Open3.popen2e("ruby", File.expand_path(script, File.dirname(entry))) do |stdin, out, wait|
    stdin.close
    first = out.gets or abort "#{script} ended at once"
    log = Thread.new { first + out.read }
    text = yield
    Process.kill("KILL", wait.pid)
    File.write(File.join(LOG_DIR, "#{name_of(entry)}.beside.log"), log.value)
    text
  end
end

# [passed, report]
def check(entry, image, regen)
  text = beside(entry) { run(entry, image) }
  return [false, "it crashed\n#{text.lines.last(20).join}"] if text.match?(CRASH_RE)

  start = text.rindex(BEGIN_MARKER) or return [false, "it never started\n#{text.lines.last(20).join}"]
  body = text[(start + BEGIN_MARKER.size)..].gsub(LOG_LINE_RE, "").gsub(TASK_END_RE, "")
  m = END_RE.match(body) or return [false, "it did not end in time\n#{body}"]
  output = body[0...m.begin(0)]
  wanted = (File.read(entry)[/^# exit: (\d+)$/, 1] || 0).to_i
  return [false, "exit status #{m[1]}\n#{output}"] if m[1].to_i != wanted

  expected = expected_of(entry)
  File.write(expected, output) if regen
  return [true, nil] if File.exist?(expected) && File.read(expected) == output

  actual = File.join(LOG_DIR, "#{name_of(entry)}.actual")
  File.write(actual, output)
  [false, "the output differs\n#{Open3.capture2e("diff", "-uN", expected, actual).first}"]
end

FileUtils.mkdir_p(LOG_DIR)
$stdout.sync = true
started = now
waiting = Queue.new(entries).close
results = {}
lock = Mutex.new
Array.new([BUILDERS, entries.size].min) do |i|
  Thread.new do
    runs = []
    while (entry = waiting.pop)
      image = File.join(BUILD_DIR, "esp-#{name_of(entry)}.bin")
      failed = build(entry, File.join(BUILD_DIR, "esp-#{i}"), image)
      runs << Thread.new(entry, image, failed) do |e, img, log|
        ok, report = log ? [false, "build\n#{log}"] : check(e, img, regen)
        lock.synchronize do
          results[e] = ok
          puts "#{ok ? "PASS" : "FAIL"} #{name_of(e)}"
          report.to_s.each_line { |l| puts "    #{l}" }
        end
      end
    end
    runs.each(&:join)
  end
end.each(&:join)
failed = entries.reject { |e| results[e] }
puts "#{entries.size} tests, #{failed.size} failed (#{(now - started).round} s)"
exit(failed.empty? ? 0 : 1)
