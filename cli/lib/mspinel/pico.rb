# frozen_string_literal: true

require "fileutils"
require "io/console"
require "open3"
require_relative "error"

module MSpinel
  # The board on the host's USB, for flash and monitor: plain Ruby, as
  # Docker on macOS cannot pass a USB device through. A running firmware
  # with the SDK's USB console is a serial port; opened at 1200 baud it
  # restarts into BOOTSEL mode, where the board is a drive that runs the .uf2
  # file copied to it.
  module Pico
    PORTS = %w[/dev/serial/by-id/usb-Raspberry_Pi_Pico* /dev/cu.usbmodem* /dev/ttyACM*].freeze
    DRIVES = %w[/Volumes/RP2350 /media/*/RP2350 /run/media/*/RP2350 /mnt/RP2350].freeze
    WAIT = 15 # seconds

    module_function

    # The serial port: the one named, or the first found; nil for none
    def port(name = nil)
      return name unless name.to_s.empty?

      PORTS.each do |glob|
        found = Dir[glob].sort
        return found.first unless found.empty?
      end
      nil
    end

    # The BOOTSEL drive (a directory with INFO_UF2.TXT): the one named, or
    # wherever the system mounts it; nil for none
    def drive(name = nil)
      dirs = name.to_s.empty? ? Dir[*DRIVES] : [name]
      dirs.find { |d| File.file?(File.join(d, "INFO_UF2.TXT")) }
    end

    def wait_for(seconds)
      deadline = now + seconds
      until (found = yield)
        return nil if now > deadline

        sleep 0.1
      end
      found
    end

    def now = Process.clock_gettime(Process::CLOCK_MONOTONIC)

    def stty(port, *args)
      out, status = Open3.capture2e("stty", RUBY_PLATFORM.include?("darwin") ? "-f" : "-F", port, *args)
      raise Error, "#{port}: #{out.strip}" unless status.success?
    end

    # Restarts a running firmware into BOOTSEL mode
    def bootsel(port)
      stty(port, "1200")
    rescue Error
      # the port can be gone before stty is done with it, which is the point
      raise if File.exist?(port)
    end

    # Writes the .uf2: over the drive, or with picotool where the system does
    # not mount it (most Linux machines without a desktop)
    def flash(uf2, port: nil, drive: nil)
      raise Error, "#{uf2} is missing" unless File.file?(uf2)

      unless self.drive(drive)
        running = self.port(port)
        if running
          puts "restarting #{running} into BOOTSEL mode"
          bootsel(running)
        end
        return picotool(uf2) if picotool?

        puts "waiting for the RP2350 drive" + (running ? "" : ": hold BOOTSEL while you plug the board in")
      end
      dir = wait_for(running || self.drive(drive) ? WAIT : 60) { self.drive(drive) } or
        raise Error, "no RP2350 drive came up. Mount it, name it with DRIVE=<dir>, or install picotool"
      puts "copying #{File.basename(uf2)} to #{dir}"
      copy(uf2, dir)
    end

    # The board restarts as soon as it has the last block, so the system may
    # report the drive gone from under the copy's end.
    def copy(uf2, dir)
      File.open(File.join(dir, File.basename(uf2)), "wb") do |f|
        f.write(File.binread(uf2))
        f.fsync
      end
    rescue Errno::EIO, Errno::ENODEV, Errno::ENXIO, Errno::ENOENT
      raise if File.directory?(dir) && File.file?(File.join(dir, "INFO_UF2.TXT"))
    end

    def picotool?
      ENV["PATH"].to_s.split(File::PATH_SEPARATOR).any? { |d| File.executable?(File.join(d, "picotool")) }
    end

    def picotool(uf2)
      puts "loading #{File.basename(uf2)} with picotool"
      # the board takes a moment to come back on the bus
      wait_for(WAIT) { system("picotool", "load", "-x", uf2) } or raise Error, "picotool could not load #{uf2}"
    end

    # Shows the console until Ctrl-], and sends it what is typed. Ctrl-T
    # Ctrl-B restarts the board into BOOTSEL mode. A port that goes away (a
    # reset) is waited for and opened again.
    def monitor(name = nil, input: $stdin, output: $stdout)
      output.sync = true
      output.puts "--- quit with Ctrl-], BOOTSEL mode with Ctrl-T Ctrl-B ---"
      loop do
        port = wait_for(WAIT) { (p = self.port(name)) && File.exist?(p) && p } or raise Error, "no board on USB; name the port with PORT=<device>"
        output.puts "--- #{port} ---"
        return if session(port, input, output) == :quit

        output.puts "\r\n--- #{port} is gone; waiting ---"
        sleep 0.3
      end
    end

    # :quit, or :gone when the port went away
    def session(port, input, output)
      stty(port, "115200", "raw", "-echo")
      File.open(port, File::RDWR | File::NOCTTY | File::NONBLOCK) do |serial|
        raw(input) { pump(serial, input, output, port) }
      end
    rescue Errno::EIO, Errno::ENXIO, Errno::ENODEV, Errno::ENOENT, EOFError
      :gone
    end

    def raw(input, &) = input.tty? ? input.raw(&) : yield

    def pump(serial, input, output, port)
      prefix = false
      sources = [serial, input]
      loop do
        ready, = IO.select(sources)
        if ready.include?(serial)
          text = serial.readpartial(4096)
          # the terminal is raw, so a lone "\n" would not return the carriage
          output.write(input.tty? ? text.gsub(/\r?\n/, "\r\n") : text)
        end
        next unless ready.include?(input)

        typed = input.read_nonblock(256, exception: false)
        if typed.nil?
          sources.delete(input) # its end: only show the console from now on
          next
        end
        next if typed == :wait_readable

        typed.each_char do |c|
          if prefix
            prefix = false
            bootsel(port) if c == "\x02"
          elsif c == "\x1d"
            return :quit
          elsif c == "\x14"
            prefix = true
          else
            serial.write(c)
          end
        end
      end
    end
  end
end
