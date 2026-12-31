# frozen_string_literal: true

require "esp_flash"
require "json"
require_relative "error"

module MSpinel
  # An ESP32 on the host's serial port, for flash and monitor, by the
  # esp_flash gem. What to write where is in the files ESP-IDF leaves in the
  # build directory.
  module Esp
    module_function

    def port(name) = EspFlash::SerialPort.resolve(name)

    def json(dir, name)
      JSON.parse(File.read(File.join(dir, name)))
    rescue Errno::ENOENT
      raise Error, "#{dir}/#{name} is missing; build the firmware first"
    end

    def flash(dir, port: nil, baud: 460_800)
      args = json(dir, "flasher_args.json")
      loader = EspFlash::Loader.open(port(port), chip: args.dig("extra_esptool_args", "chip"), baud: baud,
                                                 flash_size: EspFlash.parse_size(args.dig("flash_settings", "flash_size")))
      args["flash_files"].sort_by { |addr, _| Integer(addr, 16) }.each do |addr, file|
        loader.write_flash(Integer(addr, 16), File.binread(File.join(dir, file)), name: file)
      end
      loader.hard_reset
    rescue EspFlash::Error => e
      raise Error, e.message
    ensure
      loader&.close
    end

    def monitor(dir, port: nil, reset: true)
      project = json(dir, "project_description.json")
      EspFlash::Monitor.new(port(port), baud: Integer(project["monitor_baud"]), target: project["target"],
                                        elf: File.join(dir, project["app_elf"]), reset: reset).run
    rescue EspFlash::Error => e
      raise Error, e.message
    end
  end
end
