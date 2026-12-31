# frozen_string_literal: true

require_relative "helper"

class SpinTomlTest < CLITest
  def toml(dir, text)
    FileUtils.mkdir_p(path(dir))
    File.write(path("#{dir}/spin.toml"), text)
  end

  def dependencies(**) = MSpinel::SpinToml.dependencies(path("app"), **)

  def test_dependencies_of_dependencies
    toml "app", "[package]\nname = \"app\"\n\n[dependencies]\na = { path = \"../a\" } # ours\n"
    toml "a", "[dependencies]\nb = { path = \"../b\" }\n"
    toml "b", ""

    assert_equal({ "a" => path("a"), "b" => path("b") }, dependencies)
  end

  def test_what_is_refused
    toml "app", "[dependencies]\na = { git = \"https://example.com/a\" }\n"
    assert_match(/only path dependencies/, assert_raises(MSpinel::Error) { dependencies }.message)
    toml "app", "[dependencies]\na = { path = \"../missing\" }\n"
    assert_match(/not a directory/, assert_raises(MSpinel::Error) { dependencies }.message)
    toml "gpio", ""
    toml "app", "[dependencies]\ngpio = { path = \"../gpio\" }\n"
    assert_match(/package of mspinel's own/, assert_raises(MSpinel::Error) { dependencies(reserved: ["gpio"]) }.message)
  end
end
