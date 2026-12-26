require "shellwords"
require_relative "tools/spin_toml"
require_relative "tools/pico"

IMAGE = ENV.fetch("RPSPINEL_IMAGE", "rpspinel-dev:2.3.1")
SPINEL_CHECKOUT = ENV.fetch("SPINEL_CHECKOUT", "../spinel")
# The matz/spinel commit the image is built and tested with
SPINEL_VERSION = File.read(File.join(__dir__, ".spinel-version")).strip

# The boards of the Pico SDK (src/boards/include/boards) with an RP2350
BOARD = ENV.fetch("BOARD", "pico2")
BOARD.match?(/\A\w+\z/) or abort "BOARD=#{BOARD}: not a board's name"
BUILD_DIR = File.join("build", BOARD)
CCACHE = ENV.fetch("CCACHE", "1") == "0" ? "" : "ccache"

# The Ruby program's directory, whose main.rb is the entry point: PROJECT
# (relative to where rake was run), or lib/
def ruby_project
  dir = File.expand_path(ENV["PROJECT"].to_s.empty? ? File.join(__dir__, "lib") : ENV["PROJECT"], Rake.original_dir)
  File.file?(File.join(dir, "main.rb")) or abort "#{dir} has no main.rb; PROJECT names a directory with one"
  dir
end

# A project outside this checkout is mounted at its own path under
# /ruby-project, so a switch to another one changes the entry point and the
# build compiles it again (the same mount for both would leave the first's
# C in place when the second's files are older).
def outside_mount = "/ruby-project#{ruby_project}"

def outside_project? = !ruby_project.start_with?("#{__dir__}/")

# The entry point as the container sees it
def ruby_main
  return "#{outside_mount}/main.rb" if outside_project?

  File.join(ruby_project.delete_prefix("#{__dir__}/"), "main.rb")
end

# The project's path dependencies (its spin.toml), and theirs, as { name =>
# host directory }
def ruby_dependencies
  reserved = Dir[File.join(__dir__, "packages", "*")].map { |d| File.basename(d) }
  RPSpinel::SpinToml.dependencies(ruby_project, reserved: reserved)
rescue RPSpinel::Error => e
  abort e.message
end

# Every dependency is mounted at <this directory>/<its name>, one -I root
# for Spinel whatever the directories are called on the host; under the
# project's own path, as the project is, so two projects never share one.
def deps_mount = "/ruby-deps#{ruby_project}"

# The -I root of the dependencies as the container sees it, or nil
def deps_root
  deps_mount unless ruby_dependencies.empty?
end

def container(*cmd, image: IMAGE, env: {})
  tty = $stdin.tty? ? ["-it"] : []
  mounts = ["-v", "#{__dir__}:/project"]
  mounts += ["-v", "#{ruby_project}:#{outside_mount}"] if outside_project?
  ruby_dependencies.each { |name, dir| mounts += ["-v", "#{dir}:#{deps_mount}/#{name}:ro"] }
  sh "docker", "run", "--rm", *tty,
     "--user", "#{Process.uid}:#{Process.gid}", "-e", "HOME=/tmp", "-e", "CCACHE_DIR=/project/.ccache",
     *env.flat_map { |k, v| ["-e", "#{k}=#{v}"] },
     *mounts, "-w", "/project", image, *cmd
end

# Builds the project for BOARD in dir; usb: with the console on USB too
def build(dir: BUILD_DIR, usb: true)
  container "bash", "-ec", 'cmake "$@" >"$0/cmake.log" 2>&1 || { cat "$0/cmake.log"; exit 1; }; exec ninja -C "$0"',
            dir.tap { |d| mkdir_p d, verbose: false },
            "-S", "ports/pico-sdk", "-B", dir, "-G", "Ninja", "-DPICO_BOARD=#{BOARD}", "-DCMAKE_C_COMPILER_LAUNCHER=#{CCACHE}",
            "-DMSPINEL_MAIN=#{ruby_main}", "-DMSPINEL_DEPS=#{deps_root}", "-DMSPINEL_USB_CONSOLE=#{usb ? "ON" : "OFF"}"
end

task default: :build

desc "Build the development image (Pico SDK, FreeRTOS, rp2350sim, and Spinel from #{SPINEL_CHECKOUT})"
task :image do
  # the commit .spinel-version names, whatever the checkout is at
  tree = File.join("build", "spinel-src")
  rm_rf tree
  mkdir_p tree
  sh "git -C #{SPINEL_CHECKOUT.shellescape} archive #{SPINEL_VERSION} | tar -x -C #{tree}"
  sh "docker", "build", "--build-context", "spinel=#{tree}", "-f", "ports/pico-sdk/docker/Dockerfile", "-t", IMAGE, "."
end

desc "Build the firmware into build/<board>/ (PROJECT=<dir> builds <dir>/main.rb in place of lib/main.rb; BOARD=pico2_w for a Pico 2 W)"
task :build do
  build
end

desc "Build lib/main.rb, every example and test/path_deps/app in turn (BOARD as for rake build); what CI runs"
task "build:all" do
  projects = ["lib", *Dir["examples/*/main.rb"].sort.map { |f| File.dirname(f) }, "test/path_deps/app"]
  projects.each do |project|
    # An example that reads a config.rb builds with its config.example.rb
    example = File.join(project, "config.example.rb")
    config = File.join(project, "config.rb")
    stand_in = File.exist?(example) && !File.exist?(config)
    cp example, config if stand_in
    begin
      puts "== #{project}"
      ENV["PROJECT"] = File.join(__dir__, project)
      build
    ensure
      rm_f config if stand_in
    end
  end
end

desc "Remove the build directories (build/, and build-test/ and build-host-test/ of the tests)"
task :clean do
  rm_rf %w[build build-test build-host-test]
end

# clang-format runs in the image (its version comes with the Dockerfile),
# RuboCop on the host from the Gemfile.
CLANG_FORMAT = "clang-format-20"

def own_c_files = Dir["{core,ports,packages,test}/**/*.{c,h}"].sort

desc "Format our C (clang-format) and Ruby (RuboCop's Layout and Lint corrections)"
task :format do
  container CLANG_FORMAT, "-i", *own_c_files
  sh "bundle", "exec", "rubocop", "--autocorrect"
end

desc "Check the packages' Ruby against their contracts (tools/ffi_lint.rb), and the C and Ruby format, without changing anything (what CI runs)"
task :lint do
  ruby "tools/ffi_lint.rb"
  container CLANG_FORMAT, "--dry-run", "--Werror", *own_c_files
  sh "bundle", "exec", "rubocop"
end

desc "Show ccache's statistics for the firmware builds"
task :ccache do
  container "ccache", "--show-stats"
end

desc "Build and run the firmware on the emulated chip for SECONDS (default 15)"
task :sim, [:seconds] do |_, args|
  # without USB, or the emulator would show what goes to it as well
  dir = "#{BUILD_DIR}-sim"
  build(dir: dir, usb: false)
  seconds = Integer(args[:seconds] || ENV.fetch("SIM_SECONDS", "15"))
  # -seconds is the chip's own time, which an idle program runs through
  # faster than the wall's, and a busy one slower
  container "bash", "-c", <<~SH
    rp2350sim -fw #{dir}/main/rpspinel.elf -quiet -hang-cycles 0 -seconds #{seconds} -wall-timeout #{seconds}s \
      #{ENV.fetch("SIM_ARGS", "")} 2> >(grep -v '"wall timeout"' >&2)
    rc=$?; [ $rc = 4 ] || [ $rc = 5 ] || exit $rc
  SH
end

namespace :test do
  desc "Compile test/host/*_test.rb (with stubbed C) and test/host/c/*_test.c for the container and run them (TESTS='spi heap' to choose)"
  task :host do
    container "ruby", "tools/host_test.rb", *ENV["TESTS"].to_s.split(/[\s,]+/)
  end

  desc "Run test/sim's programs on the emulated chip against their .expected snapshots (TESTS='test/sim/gpio.rb ...' for some, REGEN=1 to write the snapshots, TEST_TIMEOUT=seconds per test)"
  task :sim do
    args = ["--board", BOARD]
    args << "--regen" if ENV["REGEN"] == "1"
    args.push("--timeout", ENV["TEST_TIMEOUT"]) if ENV["TEST_TIMEOUT"]
    container "ruby", "tools/sim_test.rb", *args, *ENV.fetch("TESTS", "").split
  end
end

# The ESP-IDF port, in the image espinel's `rake image` builds
namespace :esp do
  esp = { image: ENV.fetch("ESP_IMAGE", "espinel-idf:v6.1"), env: { "IDF_CCACHE_ENABLE" => CCACHE.empty? ? 0 : 1, "IDF_COMPONENT_MANAGER" => 0 } }

  desc "Build the firmware for an ESP32-S3 into build/esp32s3/ (PROJECT as for rake build)"
  task :build do
    container "idf.py", "-C", "ports/esp-idf", "-B", "/project/build/esp32s3", "-DSDKCONFIG=/project/build/esp32s3/sdkconfig",
              "-DIDF_TARGET=esp32s3", "-DMSPINEL_MAIN=#{ruby_main}", "-DMSPINEL_DEPS=#{deps_root}", "build", **esp
  end

  desc "Run test/conformance and test/esp-idf on the ESP32-S3 that QEMU emulates (TESTS and REGEN as for rake test:sim)"
  task :test do
    container "ruby", "tools/qemu_test.rb", *(["--regen"] if ENV["REGEN"] == "1"), *ENV.fetch("TESTS", "").split, **esp
  end
end

desc "Run the host tests, then the emulator's (rake test:host, rake test:sim)"
task :test do
  # The two read TESTS differently (a name, a path), so it picks from one
  ENV["TESTS"].to_s.empty? or abort "TESTS selects tests of one kind: use rake test:host or rake test:sim"
  Rake::Task["test:host"].invoke
  Rake::Task["test:sim"].invoke
end

desc "Build and write the firmware to the board over USB (PORT=<serial port>, DRIVE=<the BOOTSEL drive> where they are not found)"
task flash: :build do
  Pico.flash(File.join(__dir__, BUILD_DIR, "main", "rpspinel.uf2"), port: ENV["PORT"], drive: ENV["DRIVE"])
rescue Pico::Error => e
  abort "Error: #{e.message}"
end

desc "Show the board's console over USB (quit with Ctrl-]; PORT=<serial port> to choose it)"
task :monitor do
  Pico.monitor(ENV["PORT"])
rescue Pico::Error => e
  abort "Error: #{e.message}"
end

desc "Show the firmware's memory usage"
task :size do
  container "arm-none-eabi-size", "-A", "-d", "#{BUILD_DIR}/main/rpspinel.elf"
end

desc "Print the C that Spinel generates for lib/main.rb (or PROJECT=<dir>; TASK=<name> for its tasks/<name>.rb)"
task :c do
  entry = ruby_main
  entry = File.join(File.dirname(entry), "tasks", "#{ENV["TASK"]}.rb") unless ENV["TASK"].to_s.empty?
  includes = ["-I", "packages"]
  includes += ["-I", deps_root] if deps_root
  container "spinel", *includes, entry, "-S"
end

desc "Name the code at addresses, a panic's say: rake addr2line ADDRS='0x1000760a 0x1002c085'"
task :addr2line do
  addrs = ENV.fetch("ADDRS") { abort "set ADDRS to the addresses" }.split
  container "arm-none-eabi-addr2line", "-pfiaC", "-e", "#{BUILD_DIR}/main/rpspinel.elf", *addrs
end

desc "Open a shell in the container"
task :shell do
  container "bash"
end

desc "Run a command in the container: rake exec CMD='picotool info build/pico2/main/rpspinel.uf2'"
task :exec do
  cmd = ENV.fetch("CMD") { abort "set CMD to the command to run" }
  container "bash", "-c", cmd
end
