require "shellwords"
require_relative "cli/lib/mspinel/board"
require_relative "cli/lib/mspinel/spin_toml"

IMAGE = ENV.fetch("MSPINEL_PICO_IMAGE", "mspinel-pico-sdk:2.3.1")
SPINEL_CHECKOUT = ENV.fetch("SPINEL_CHECKOUT", "../spinel")
# The matz/spinel commit the image is built and tested with
SPINEL_VERSION = File.read(File.join(__dir__, ".spinel-version")).strip

# The board built for, boards/<name>/, which names its SDK (ports/<sdk>/)
BOARD = begin
  MSpinel::Board.new(ENV.fetch("BOARD", MSpinel::Board::DEFAULT))
rescue MSpinel::Error => e
  abort e.message
end
BUILD_DIR = File.join("build", BOARD.name)
CCACHE = ENV.fetch("CCACHE", "1") == "0" ? "" : "ccache"
# The same for an ESP32, with ESP-IDF
ESP_IMAGE = ENV.fetch("MSPINEL_ESP_IMAGE", "mspinel-esp-idf:v6.1")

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
  reserved = Dir[File.join(__dir__, "packages", "*")].map { |d| File.basename(d) } << "board"
  MSpinel::SpinToml.dependencies(ruby_project, reserved: reserved)
rescue MSpinel::Error => e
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

# The same in the image that has the board's SDK
def board_container(*cmd)
  return container(*cmd) unless BOARD.esp?

  container(*cmd, image: ESP_IMAGE, env: { "IDF_CCACHE_ENABLE" => CCACHE.empty? ? 0 : 1, "IDF_COMPONENT_MANAGER" => 0 })
end

def program_options = ["-DMSPINEL_BOARD=#{BOARD.name}", "-DMSPINEL_MAIN=#{ruby_main}", "-DMSPINEL_DEPS=#{deps_root}"]

def idf(dir)
  ["idf.py", "-C", "ports/esp-idf", "-B", "/project/#{dir}", "-DSDKCONFIG=/project/#{dir}/sdkconfig", "-DIDF_TARGET=#{BOARD.chip}", *program_options]
end

# Builds the project for BOARD in dir; usb: with the console on USB too (an
# ESP32's always is)
def build(dir: BUILD_DIR, usb: true)
  return board_container(*idf(dir), "build") if BOARD.esp?

  container "bash", "-ec", 'cmake "$@" >"$0/cmake.log" 2>&1 || { cat "$0/cmake.log"; exit 1; }; exec ninja -C "$0"',
            dir.tap { |d| mkdir_p d, verbose: false },
            "-S", "ports/pico-sdk", "-B", dir, "-G", "Ninja", "-DCMAKE_C_COMPILER_LAUNCHER=#{CCACHE}",
            *program_options, "-DMSPINEL_USB_CONSOLE=#{usb ? "ON" : "OFF"}"
end

# The firmware's ELF file
def elf = File.join(BUILD_DIR, BOARD.elf)

# The packages a project requires that BOARD's port has no C for yet
def unported(project)
  ruby = Dir[File.join(project, "**", "*.rb")].map { |f| File.read(f) }.join("\n")
  ruby.scan(/^\s*require "([\w\/]+)"/).flatten.uniq.select do |name|
    ports = File.join("packages", name, "ports")
    File.directory?(ports) && !File.directory?(File.join(ports, BOARD.port))
  end
end

task default: :build

desc "Build the development image of BOARD's SDK: the Pico SDK, FreeRTOS and rp2350sim, or ESP-IDF, with Spinel from #{SPINEL_CHECKOUT}"
task :image do
  # the commit .spinel-version names, whatever the checkout is at
  tree = File.join("build", "spinel-src")
  rm_rf tree
  mkdir_p tree
  sh "git -C #{SPINEL_CHECKOUT.shellescape} archive #{SPINEL_VERSION} | tar -x -C #{tree}"
  sh "docker", "build", "--build-context", "spinel=#{tree}",
     "-f", "ports/#{BOARD.port}/docker/Dockerfile", "-t", BOARD.esp? ? ESP_IMAGE : IMAGE, "."
end

desc "Build the release image #{BOARD.image} on the development image of BOARD's SDK: what the mspinel gem (cli/) builds with"
task "release:image" do
  sh "docker", "build", "--build-arg", "BASE=#{BOARD.esp? ? ESP_IMAGE : IMAGE}", "--build-arg", "VERSION=#{MSpinel::VERSION}",
     "-f", "docker/release.Dockerfile", "--target", BOARD.port, "-t", BOARD.image, "."
end

desc "Build the firmware into build/<board>/ (PROJECT=<dir> builds <dir>/main.rb in place of lib/main.rb; BOARD=<name> for another board: #{MSpinel::Board.names.join(", ")})"
task :build do
  build
end

desc "Build lib/main.rb, every example and test/path_deps/app in turn (BOARD as for rake build), but what needs a package the board has no port of; what CI runs"
task "build:all" do
  projects = ["lib", *Dir["examples/*/main.rb"].sort.map { |f| File.dirname(f) }, "test/path_deps/app"]
  projects.each do |project|
    missing = unported(project)
    next puts "== #{project}: left out, #{BOARD.port} has no port of #{missing.join(", ")}" unless missing.empty?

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

# QEMU's ESP32, from its ROM's banner on. Ends with timeout's 124, and idf.py
# has to be waited for: it takes QEMU down with it.
def qemu(seconds)
  build
  board_container "bash", "-c", <<~SH, *idf(BUILD_DIR)
    timeout #{seconds} "$0" "$@" qemu </dev/null > >(sed -u -n '/ESP-ROM/,$p') 2>&1
    rc=$?; [ $rc = 124 ] || exit $rc
  SH
end

desc "Build and run the firmware on the emulated chip for SECONDS (default 15)"
task :sim, [:seconds] do |_, args|
  seconds = Integer(args[:seconds] || ENV.fetch("SIM_SECONDS", "15"))
  next qemu(seconds) if BOARD.esp?

  # without USB, or the emulator would show what goes to it as well
  dir = "#{BUILD_DIR}-sim"
  build(dir: dir, usb: false)
  # -seconds is the chip's own time, which an idle program runs through
  # faster than the wall's, and a busy one slower
  container "bash", "-c", <<~SH
    rp2350sim -fw #{dir}/main/mspinel.elf -quiet -hang-cycles 0 -seconds #{seconds} -wall-timeout #{seconds}s \
      #{ENV.fetch("SIM_ARGS", "")} 2> >(grep -v '"wall timeout"' >&2)
    rc=$?; [ $rc = 4 ] || [ $rc = 5 ] || exit $rc
  SH
end

namespace :test do
  desc "Compile test/host/*_test.rb (with stubbed C) and test/host/c/*_test.c for the container and run them (TESTS='spi heap' to choose)"
  task :host do
    container "ruby", "tools/host_test.rb", *ENV["TESTS"].to_s.split(/[\s,]+/)
  end

  desc "Run the programs of test/conformance, and of test/sim (RP2350) or test/esp-idf (ESP32-S3), on BOARD's emulated chip against their .expected snapshots (TESTS='test/sim/gpio.rb ...' for some, REGEN=1 to write the snapshots)"
  task :sim do
    args = ["--board", BOARD.name]
    args << "--regen" if ENV["REGEN"] == "1"
    next board_container "ruby", "tools/qemu_test.rb", *args, *ENV.fetch("TESTS", "").split if BOARD.esp?

    args.push("--timeout", ENV["TEST_TIMEOUT"]) if ENV["TEST_TIMEOUT"]
    container "ruby", "tools/sim_test.rb", *args, *ENV.fetch("TESTS", "").split
  end
end

desc "Run the tests of the mspinel command (cli/test/) on the host"
task "test:cli" do
  Dir["cli/test/*_test.rb"].sort.each { |test| ruby test }
end

desc "Run the command's tests, the host tests, then the emulator's (rake test:cli, rake test:host, rake test:sim)"
task :test do
  # The two read TESTS differently (a name, a path), so it picks from one
  ENV["TESTS"].to_s.empty? or abort "TESTS selects tests of one kind: use rake test:host or rake test:sim"
  Rake::Task["test:cli"].invoke
  Rake::Task["test:host"].invoke
  Rake::Task["test:sim"].invoke
end

# Runs the block with the host's side of BOARD at hand: MSpinel::Pico or Esp
def host_tool
  require_relative "cli/lib/mspinel/#{BOARD.esp? ? "esp" : "pico"}"
  yield
rescue MSpinel::Error => e
  abort "Error: #{e.message}"
end

desc "Build and write the firmware to the board over USB (PORT=<serial port>, and DRIVE=<the BOOTSEL drive> of a Pico, where they are not found; BAUD for an ESP32)"
task flash: :build do
  host_tool do
    if BOARD.esp?
      MSpinel::Esp.flash(File.join(__dir__, BUILD_DIR), port: ENV["PORT"], baud: Integer(ENV.fetch("BAUD", "460800")))
    else
      MSpinel::Pico.flash(File.join(__dir__, BUILD_DIR, "main", "mspinel.uf2"), port: ENV["PORT"], drive: ENV["DRIVE"])
    end
  end
end

desc "Show the board's console over USB (quit with Ctrl-]; PORT=<serial port> to choose it)"
task :monitor do
  host_tool { BOARD.esp? ? MSpinel::Esp.monitor(File.join(__dir__, BUILD_DIR), port: ENV["PORT"]) : MSpinel::Pico.monitor(ENV["PORT"]) }
end

desc "Show the firmware's memory usage"
task :size do
  board_container "#{BOARD.toolchain}-size", "-A", "-d", elf
end

desc "Print the C that Spinel generates for lib/main.rb (or PROJECT=<dir>; TASK=<name> for its tasks/<name>.rb)"
task :c do
  entry = ruby_main
  entry = File.join(File.dirname(entry), "tasks", "#{ENV["TASK"]}.rb") unless ENV["TASK"].to_s.empty?
  includes = ["-I", "packages", "-I", "boards/#{BOARD.name}"]
  includes += ["-I", deps_root] if deps_root
  container "spinel", *includes, entry, "-S"
end

desc "Name the code at addresses, a panic's say: rake addr2line ADDRS='0x1000760a 0x1002c085'"
task :addr2line do
  addrs = ENV.fetch("ADDRS") { abort "set ADDRS to the addresses" }.split
  board_container "#{BOARD.toolchain}-addr2line", "-pfiaC", "-e", elf, *addrs
end

desc "Open a shell in the container"
task :shell do
  board_container "bash"
end

desc "Run a command in the container: rake exec CMD='picotool info build/pico2/main/mspinel.uf2'"
task :exec do
  cmd = ENV.fetch("CMD") { abort "set CMD to the command to run" }
  board_container "bash", "-c", cmd
end
