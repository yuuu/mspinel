# frozen_string_literal: true

require_relative "error"
require_relative "version"

module MSpinel
  # A board, by the name of its directory (boards/<name>/, see
  # boards/README.md): what the build needs to know of it on the host.
  class Board
    # The port and the chip of each boards/<name>/board.json. The gem has no
    # boards/ beside it, only the images do; cli/test/board_test.rb holds the
    # two together.
    ALL = {
      "pico2" => %w[pico-sdk rp2350],
      "pico2_w" => %w[pico-sdk rp2350],
      "xiao_esp32s3" => %w[esp-idf esp32s3]
    }.freeze
    DEFAULT = "pico2"

    # The release image of each port, and what names another in its place
    IMAGE_VARIABLES = { "pico-sdk" => "MSPINEL_RELEASE_PICO_IMAGE", "esp-idf" => "MSPINEL_RELEASE_ESP_IMAGE" }.freeze

    attr_reader :name, :port, :chip

    def self.names = ALL.keys

    def initialize(name)
      @name = name
      @port, @chip = ALL.fetch(name) { raise Error, "no such board: #{name} (there are #{Board.names.join(", ")})" }
    end

    def esp? = port == "esp-idf"

    # The image that has the port's SDK, Spinel and mspinel itself
    # (docker/release.Dockerfile)
    def image
      named = ENV[IMAGE_VARIABLES.fetch(port)].to_s
      named.empty? ? "ghcr.io/yuuu/mspinel:#{VERSION}-#{port}" : named
    end

    # The prefix of the tools that read the firmware
    def toolchain = esp? ? "xtensa-#{chip}-elf" : "arm-none-eabi"

    # The firmware's ELF file in the build directory
    def elf = esp? ? "mspinel.elf" : "main/mspinel.elf"
  end
end
