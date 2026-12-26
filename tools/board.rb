# frozen_string_literal: true

require "json"

module RPSpinel
  # A board, by its directory (boards/<name>/, see boards/README.md): what
  # the build needs to know of it.
  class Board
    DIR = File.expand_path("../boards", __dir__)

    attr_reader :name, :port, :chip

    def self.names = Dir[File.join(DIR, "*", "board.json")].map { |f| File.basename(File.dirname(f)) }.sort

    def initialize(name)
      raise ArgumentError, "BOARD=#{name}: no such board (#{Board.names.join(", ")}; see boards/README.md)" unless Board.names.include?(name)

      @name = name
      @port, @chip = JSON.parse(File.read(File.join(DIR, name, "board.json"))).values_at("port", "chip")
    end

    def esp? = port == "esp-idf"
  end
end
