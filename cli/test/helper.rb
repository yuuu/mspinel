# frozen_string_literal: true

require "minitest/autorun"
require "fileutils"
require "tmpdir"
require_relative "../lib/mspinel/cli"

# Runs the command in a directory of its own, with a docker on PATH that
# only writes down what it was called with
class CLITest < Minitest::Test
  DOCKER = <<~'SH'
    #!/bin/sh
    if [ "$1 $2" = "image inspect" ]; then
      [ -f "$FAKE/absent" ] && { rm "$FAKE/absent"; exit 1; }
      cat "$FAKE/id"
      exit 0
    fi
    for a in "$@"; do printf '%s\n' "$a"; done > "$FAKE/call.$(ls "$FAKE" | wc -l)"
    [ ! -f "$FAKE/fail" ]
  SH
  VARIABLES = [*MSpinel::Board::IMAGE_VARIABLES.values, "PORT", "DRIVE", "BAUD", "PATH", "FAKE"].freeze

  def setup
    @env = VARIABLES.to_h { |k| [k, ENV.fetch(k, nil)] }
    VARIABLES.each { |k| ENV.delete(k) unless k == "PATH" }
    @tmp = File.realpath(Dir.mktmpdir("mspinel-cli"))
    @fake = File.join(@tmp, "fake")
    bin = File.join(@tmp, "bin")
    FileUtils.mkdir_p([@fake, bin])
    File.write(File.join(bin, "docker"), DOCKER)
    File.chmod(0o755, File.join(bin, "docker"))
    File.write(File.join(@fake, "id"), "sha256:one\n")
    ENV["FAKE"] = @fake
    ENV["PATH"] = "#{bin}:#{@env["PATH"]}"
  end

  def teardown
    @env.each { |k, v| ENV[k] = v }
    FileUtils.rm_rf(@tmp)
  end

  # Runs the command in the test's directory; its output
  def mspinel(*argv)
    capture_io { MSpinel::CLI.new.run(["-C", @tmp, *argv]) }.first
  end

  def refuses(message, *argv)
    e = assert_raises(MSpinel::Error, OptionParser::ParseError) { mspinel(*argv) }
    assert_match message, e.message
  end

  # The calls of docker so far, less those that inspect
  def calls
    Dir[File.join(@fake, "call.*")].sort_by { |f| File.mtime(f) }.map { |f| File.read(f).lines(chomp: true) }
  end

  def path(name) = File.join(@tmp, name)
end
