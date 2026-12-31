# frozen_string_literal: true

require "fileutils"
require "open3"
require "optparse"
require "shellwords"
require_relative "board"
require_relative "error"
require_relative "spin_toml"
require_relative "version"

module MSpinel
  # The mspinel command. A project is a directory with a main.rb (and,
  # beside it, the files it pulls in, tasks/<name>.rb and a spin.toml). It is
  # built in the release image of its board's SDK (docker/release.Dockerfile),
  # where mspinel itself is at /opt/mspinel, with the project mounted at
  # /project; build/<board>/ and .ccache/ are kept in the project. Flashing
  # and the monitor run on the host, as Docker on macOS cannot pass USB
  # devices through.
  class CLI
    ROOT = "/opt/mspinel"
    PROJECT_MOUNT = "/project"
    DEPS_MOUNT = "/project-deps"
    # The board a project is for, by name
    BOARD_FILE = ".mspinel-board"
    # In a build directory: the image it was built with
    IMAGE_FILE = ".mspinel-image"

    # What mspinel new writes
    MAIN_RB = <<~'RUBY'
      require "board"

      # The program's entry point. Other files beside it are pulled in with
      # require_relative, mspinel's packages with require (gpio, led, i2c,
      # network, ...), and tasks/<name>.rb run as programs of their own
      # (Task.new(:name)).
      puts "Hello from #{Board::NAME}"
      3.times do |i|
        puts "tick #{i}"
        sleep 0.1
      end
    RUBY

    GITIGNORE = <<~TEXT
      /build/
      /.ccache/
      /config.rb
    TEXT

    USAGE = <<~TEXT
      usage: mspinel [-C DIR] <command> [options]

      Project
        new DIR [--example NAME]  create a project (from one of the examples)
        examples                  list the examples
        boards                    list the boards
      Build (in Docker)
        build                     build the firmware into build/<board>/
        sim [SECONDS] [-- ARG...] build it and run it on the emulated chip, for 15
                                  seconds (ARGs go to rp2350sim, for an RP2350)
        size                      show the firmware's memory usage
        c [TASK]                  print the C Spinel generates for main.rb (or tasks/TASK.rb)
        addr2line ADDR...         name the code at addresses, a panic's say
        menuconfig                change ESP-IDF's settings (an ESP32's)
        clean                     remove what was built, for every board
        shell                     open a shell in the image, the project at #{PROJECT_MOUNT}
      Board (on this host, over USB)
        flash [monitor] [--port P] [--drive DIR] [--baud B]
                                  build and write the firmware (and show the console)
        monitor [--port P] [--no-reset]
                                  show the board's console (quit with Ctrl-])
      version                     the gem's version and the images'

      -C DIR runs in DIR (default: the current directory). Every command takes
      --board NAME; without it the board is the one #{BOARD_FILE} names, which
      mspinel new writes, or #{Board::DEFAULT}.
      #{Board::IMAGE_VARIABLES.values.join(" and ")} name other images.
    TEXT

    COMMANDS = %w[new examples boards build sim size c addr2line menuconfig clean shell flash monitor version].freeze

    def self.start(argv)
      new.run(argv)
    rescue Error, OptionParser::ParseError => e
      warn "error: #{e.message}"
      exit 1
    rescue Interrupt
      exit 130
    end

    def run(argv)
      argv = argv.dup
      @dir = Dir.pwd
      if argv.first == "-C"
        argv.shift
        @dir = File.expand_path(argv.shift || raise(Error, "-C needs a directory"))
      end
      command = argv.shift
      case command
      when nil, "help", "--help", "-h" then return puts(USAGE)
      when "--version", "-v" then command = "version"
      end
      raise Error, "unknown command #{command}\n#{USAGE}" unless COMMANDS.include?(command)

      send(:"cmd_#{command}", argv)
    end

    private

    # Takes the options off argv, --board and those the block adds, and
    # refuses more arguments than max
    def options(argv, usage, max: 0)
      OptionParser.new do |o|
        o.banner = "usage: mspinel #{usage}"
        o.on("--board NAME", "the board: #{Board.names.join(", ")}") { |v| @board = Board.new(v) }
        yield o if block_given?
      end.parse!(argv)
      raise Error, "too many arguments: #{argv.drop(max).join(" ")} (usage: mspinel #{usage})" if argv.size > max
    end

    # The project's directory, which must have a main.rb
    def project
      raise Error, "#{@dir} has no main.rb: run mspinel in a project's directory (or give -C DIR), or create one with mspinel new" unless File.file?(File.join(@dir, "main.rb"))

      @dir
    end

    # --board's, the project's, or the default
    def board
      @board ||= begin
        file = File.join(@dir, BOARD_FILE)
        name = File.file?(file) ? File.read(file).strip : ""
        Board.new(name.empty? ? Board::DEFAULT : name)
      end
    end

    # The build directory, as the project has it; sim: that of the emulator's
    # firmware, an RP2350's without the console on USB
    def build_dir(sim: false) = "build/#{board.name}#{"-sim" if sim && !board.esp?}"

    def dependencies
      @dependencies ||= SpinToml.dependencies(project, reserved: ["board"])
    end

    def deps_root = dependencies.empty? ? "" : DEPS_MOUNT

    # The image's id, pulling it first where it is not here
    def image_id
      @image_id ||= local_image_id(board.image) || begin
        warn "pulling #{board.image}, which takes a while the first time"
        docker("pull", board.image) or raise Error, "#{board.image} could not be pulled"
        local_image_id(board.image) or raise Error, "#{board.image} could not be inspected"
      end
    end

    def local_image_id(image)
      out, status = Open3.capture2e("docker", "image", "inspect", "--format", "{{.Id}}", image)
      out.strip if status.success?
    rescue Errno::ENOENT
      raise Error, "docker could not be run: is Docker installed and on PATH?"
    end

    # true, or false when it failed
    def docker(*args)
      ok = system("docker", *args)
      raise Error, "docker could not be run: is Docker installed and on PATH?" if ok.nil?

      ok
    end

    # Runs cmd in the board's image as this user. mount: :project mounts the
    # project at /project and each dependency at /project-deps/<name>, :dir
    # the directory alone (a project being created), nil nothing. what: how
    # an error names it.
    def container(*cmd, mount: :project, what: cmd.first)
      image_id
      args = ["run", "--rm", "--init"]
      # a terminal turns "\n" into "\r\n", which a pipe or a file is spared
      args << ($stdout.tty? ? "-it" : "-i") if $stdin.tty?
      args.push("--user", "#{Process.uid}:#{Process.gid}") unless Gem.win_platform?
      args.push("-e", "HOME=/tmp")
      if mount
        args.push("-v", "#{mount == :project ? project : @dir}:#{PROJECT_MOUNT}", "-w", PROJECT_MOUNT)
      end
      if mount == :project
        args.push("-e", "CCACHE_DIR=#{PROJECT_MOUNT}/.ccache")
        args.push("-e", "IDF_CCACHE_ENABLE=1") if board.esp?
        dependencies.each { |name, dir| args.push("-v", "#{dir}:#{DEPS_MOUNT}/#{name}:ro") }
      end
      docker(*args, board.image, *cmd) or raise Error, "#{what} failed in the image (status #{$?.exitstatus})"
    end

    def program_options = ["-DMSPINEL_BOARD=#{board.name}", "-DMSPINEL_MAIN=#{PROJECT_MOUNT}/main.rb", "-DMSPINEL_DEPS=#{deps_root}"]

    # idf.py on mspinel's tree, with the build directory and its sdkconfig in
    # the project, whose sdkconfig.defaults go over mspinel's
    def idf(*args)
      dir = "#{PROJECT_MOUNT}/#{build_dir}"
      defaults = ["#{ROOT}/ports/esp-idf/sdkconfig.defaults"]
      defaults << "#{PROJECT_MOUNT}/sdkconfig.defaults" if File.file?(File.join(project, "sdkconfig.defaults"))
      ["idf.py", "-C", "#{ROOT}/ports/esp-idf", "-B", dir, "-DSDKCONFIG=#{dir}/sdkconfig",
       "-DSDKCONFIG_DEFAULTS=#{defaults.join(";")}", "-DIDF_TARGET=#{board.chip}", *program_options, *args]
    end

    # Readies the build directory. One of another image goes: its objects can
    # be newer than the sources of the image, which would not be compiled.
    def prepare(dir)
      dir = File.join(project, dir)
      stamp = File.join(dir, IMAGE_FILE)
      if File.directory?(dir) && !(File.file?(stamp) && File.read(stamp).strip == image_id)
        puts "#{dir} was built with another image; building it anew"
        FileUtils.rm_rf(dir)
      end
      FileUtils.mkdir_p(dir)
      File.write(stamp, "#{image_id}\n")
    end

    def build(sim: false)
      dir = build_dir(sim: sim)
      prepare(dir)
      return container(*idf("build"), what: "the build") if board.esp?

      container "bash", "-ec", 'cmake "$@" >"$0/cmake.log" 2>&1 || { cat "$0/cmake.log"; exit 1; }; exec ninja -C "$0"', dir,
                "-S", "#{ROOT}/ports/pico-sdk", "-B", dir, "-G", "Ninja", "-DCMAKE_C_COMPILER_LAUNCHER=ccache",
                *program_options, "-DMSPINEL_USB_CONSOLE=#{sim ? "OFF" : "ON"}", what: "the build"
    end

    # The firmware's ELF file, which mspinel build must have left
    def elf
      path = File.join(build_dir, board.elf)
      File.file?(File.join(project, path)) or raise Error, "#{path} is missing; run mspinel build first"
      path
    end

    def cmd_new(argv)
      example = nil
      options(argv, "new DIR [--board NAME] [--example NAME]", max: 1) do |o|
        o.on("--example NAME", "start from an example (mspinel examples lists them)") { |v| example = v }
      end
      raise Error, "new needs a directory" if argv.empty?
      raise Error, "no such example: #{example}" if example && !example.match?(/\A[a-z0-9_]+\z/)

      # not the board of a project it is made from inside of
      @board ||= Board.new(Board::DEFAULT)
      dir = File.expand_path(argv.first, @dir)
      raise Error, "#{dir} is a file" if File.file?(dir)
      raise Error, "#{dir} exists and is not empty" if File.directory?(dir) && !Dir.empty?(dir)

      created = !File.directory?(dir)
      FileUtils.mkdir_p(dir)
      @dir = dir
      begin
        example ? copy_example(example) : File.write(File.join(dir, "main.rb"), MAIN_RB)
      rescue Error, Interrupt
        FileUtils.rm_rf(dir) if created
        raise
      end
      File.write(File.join(dir, ".gitignore"), GITIGNORE)
      File.write(File.join(dir, BOARD_FILE), "#{board.name}\n")
      puts "created #{dir}, for the board #{board.name}"
      puts "  copy config.example.rb to config.rb and fill it in first" if File.file?(File.join(dir, "config.example.rb"))
      puts "  cd #{Shellwords.escape(dir)} && mspinel sim      # or mspinel flash monitor, with a board attached"
    end

    def copy_example(name)
      script = 'test -d "$0" || { echo "no such example (mspinel examples lists them)" >&2; exit 1; }; cp -R "$0/." .'
      container "sh", "-c", script, "#{ROOT}/examples/#{name}", mount: :dir, what: "copying the example"
    end

    def cmd_examples(argv)
      options(argv, "examples [--board NAME]")
      container "ls", "#{ROOT}/examples", mount: nil
    end

    def cmd_boards(argv)
      options(argv, "boards")
      Board.names.each do |name|
        b = Board.new(name)
        puts "#{name == board.name ? "*" : " "} #{name.ljust(14)} #{b.chip} (#{b.port})"
      end
    end

    def cmd_build(argv)
      options(argv, "build [--board NAME]")
      build
    end

    def cmd_sim(argv)
      at = argv.index("--")
      devices = at ? argv.slice!(at..).drop(1) : []
      options(argv, "sim [SECONDS] [--board NAME] [-- ARG...]", max: 1)
      seconds = Integer(argv.first || "15", exception: false)
      raise Error, "#{argv.first} is not a number of seconds" unless seconds&.positive?
      raise Error, "QEMU takes no arguments; only an RP2350's emulator does" if board.esp? && !devices.empty?

      build(sim: true)
      board.esp? ? qemu(seconds) : rp2350sim(seconds, devices)
    end

    # From the ROM's banner on. A run ends with timeout's 124, and idf.py has
    # to be waited for: it takes QEMU down with it.
    def qemu(seconds)
      emulate <<~SH, *idf("qemu")
        timeout #{seconds} "$0" "$@" </dev/null > >(sed -u -n '/ESP-ROM/,$p') 2>&1 &
      SH
    end

    # -seconds is the chip's own time, which an idle program runs through
    # faster than the wall's, and a busy one slower; either is the end
    # (statuses 4 and 5)
    def rp2350sim(seconds, devices)
      emulate <<~SH, "rp2350sim", "-fw", "#{build_dir(sim: true)}/#{board.elf}", "-quiet", "-hang-cycles", "0", "-seconds", seconds.to_s, "-wall-timeout", "#{seconds}s", *devices
        "$0" "$@" 2> >(grep -v '"wall timeout"' >&2) &
      SH
    end

    # Runs the script's one background job, and takes it down on Ctrl-C
    def emulate(script, *cmd)
      container "bash", "-c", <<~SH, *cmd, what: "the emulator"
        #{script.chomp}
        t=$!
        trap 'stopped=1; kill -TERM $t 2>/dev/null' INT TERM
        wait $t; rc=$?
        [ -z "$stopped" ] || { wait $t; exit 0; }
        wait
        case $rc in #{board.esp? ? "124" : "4|5"}) exit 0 ;; *) exit $rc ;; esac
      SH
    end

    def cmd_size(argv)
      options(argv, "size [--board NAME]")
      container "#{board.toolchain}-size", "-A", "-d", elf
    end

    def cmd_c(argv)
      options(argv, "c [TASK] [--board NAME]", max: 1)
      entry = argv.empty? ? "main.rb" : "tasks/#{argv.first}.rb"
      File.file?(File.join(project, entry)) or raise Error, "the project has no #{entry}"
      includes = ["-I", "#{ROOT}/packages", "-I", "#{ROOT}/boards/#{board.name}"]
      includes.push("-I", DEPS_MOUNT) unless dependencies.empty?
      container "spinel", *includes, "#{PROJECT_MOUNT}/#{entry}", "-S"
    end

    def cmd_addr2line(argv)
      options(argv, "addr2line ADDR... [--board NAME]", max: Float::INFINITY)
      raise Error, "addr2line needs the addresses" if argv.empty?

      container "#{board.toolchain}-addr2line", "-pfiaC", "-e", elf, *argv
    end

    def cmd_menuconfig(argv)
      options(argv, "menuconfig [--board NAME]")
      raise Error, "menuconfig is ESP-IDF's; #{board.name} is not an ESP32 board" unless board.esp?

      prepare(build_dir)
      container(*idf("menuconfig"))
      puts "kept in #{build_dir}/sdkconfig until mspinel clean or another version of mspinel; what is to last goes in the project's sdkconfig.defaults"
    end

    def cmd_clean(argv)
      options(argv, "clean")
      build = File.join(project, "build")
      Board.names.each { |name| FileUtils.rm_rf([File.join(build, name), File.join(build, "#{name}-sim")]) }
      Dir.rmdir(build) if File.directory?(build) && Dir.empty?(build)
    end

    def cmd_shell(argv)
      options(argv, "shell [--board NAME]")
      container "bash"
    end

    # The options of flash and monitor. PORT, DRIVE and BAUD stand in for
    # them, as they do for the Rakefile.
    def usb_options(argv, usage)
      usb = { port: ENV.fetch("PORT", nil), drive: ENV.fetch("DRIVE", nil), baud: Integer(ENV.fetch("BAUD", "460800"), exception: false), reset: true }
      options(argv, usage) do |o|
        o.on("--port PORT", "the serial port (default: the board found)") { |v| usb[:port] = v }
        o.on("--drive DIR", "where an RP2350's BOOTSEL drive is mounted (default: looked for)") { |v| usb[:drive] = v }
        o.on("--baud BAUD", Integer, "an ESP32's flashing rate (#{usb[:baud]})") { |v| usb[:baud] = v }
        o.on("--no-reset", "show an ESP32's console without restarting it") { usb[:reset] = false }
      end
      raise Error, "BAUD is not a number" unless usb[:baud]

      usb
    end

    # flash, and then the console with `mspinel flash monitor`
    def cmd_flash(argv)
      monitor = argv.delete("monitor")
      usb = usb_options(argv, "flash [monitor] [--board NAME] [--port PORT] [--drive DIR] [--baud BAUD]")
      build
      dir = File.join(project, build_dir)
      if board.esp?
        require_relative "esp"
        Esp.flash(dir, port: usb[:port], baud: usb[:baud])
      else
        require_relative "pico"
        Pico.flash(File.join(dir, "main", "mspinel.uf2"), port: usb[:port], drive: usb[:drive])
      end
      show_console(usb) if monitor
    end

    def cmd_monitor(argv)
      show_console(usb_options(argv, "monitor [--board NAME] [--port PORT] [--no-reset]"))
    end

    def show_console(usb)
      if board.esp?
        require_relative "esp"
        Esp.monitor(File.join(project, build_dir), port: usb[:port], reset: usb[:reset])
      else
        require_relative "pico"
        Pico.monitor(usb[:port])
      end
    end

    # An image that is not here is named and not pulled
    def cmd_version(argv)
      options(argv, "version")
      puts "mspinel #{VERSION}"
      Board.names.map { |name| Board.new(name) }.uniq(&:port).each do |b|
        next puts "#{b.image} (not pulled yet)" unless local_image_id(b.image)

        puts b.image
        $stdout.flush

        sdk = b.esp? ? "idf.py --version" : 'echo "Pico SDK $(sed -n "s/^ *set(PICO_SDK_VERSION_\(MAJOR\|MINOR\|REVISION\) \([0-9]*\)).*/\2/p" $PICO_SDK_PATH/pico_sdk_version.cmake | paste -sd.)"'
        docker("run", "--rm", b.image, "sh", "-c", "sed 's/^/  mspinel /' #{ROOT}/VERSION; { spinel --version; #{sdk}; } | sed 's/^/  /'")
      end
    end
  end
end
