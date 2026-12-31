# frozen_string_literal: true

require "json"
require_relative "helper"

class BoardTest < Minitest::Test
  # The gem's table is the repository's boards/
  def test_the_boards_are_those_of_the_repository
    files = Dir[File.expand_path("../../boards/*/board.json", __dir__)]
    refute_empty files
    boards = files.to_h { |f| [File.basename(File.dirname(f)), JSON.parse(File.read(f)).values_at("port", "chip")] }

    assert_equal boards, MSpinel::Board::ALL, "cli/lib/mspinel/board.rb and boards/*/board.json differ"
  end

  def test_every_port_has_an_image
    assert_equal MSpinel::Board::ALL.values.map(&:first).uniq.sort, MSpinel::Board::IMAGE_VARIABLES.keys.sort
  end

  def test_no_such_board
    e = assert_raises(MSpinel::Error) { MSpinel::Board.new("pico3") }
    assert_match(/no such board: pico3 .*pico2_w/, e.message)
  end
end
