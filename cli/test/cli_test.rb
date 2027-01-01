# frozen_string_literal: true

require_relative "helper"

class ProjectTest < CLITest
  def test_new_writes_a_project_without_docker
    mspinel "new", "hello", "--board", "xiao_esp32s3"

    assert_equal %w[.gitignore .mspinel-board main.rb], Dir.children(path("hello")).sort
    assert_equal "xiao_esp32s3\n", File.read(path("hello/.mspinel-board"))
    assert_empty calls
  end

  def test_new_keeps_out_of_a_directory_in_use
    FileUtils.mkdir_p(path("full"))
    File.write(path("full/notes"), "")

    refuses(/not empty/, "new", "full")
    assert_equal %w[notes], Dir.children(path("full"))
  end

  def test_new_from_an_example_that_fails_leaves_nothing
    File.write(File.join(@fake, "fail"), "")

    refuses(/failed in the image/, "new", "hello", "--example", "nothing")
    refute_path_exists path("hello")
  end

  def test_new_refuses_what_is_no_name
    refuses(/no such example/, "new", "hello", "--example", "../core")
    refuses(/no such board/, "new", "hello", "--board", "pico3")
    refute_path_exists path("hello")
  end

  def test_a_directory_without_main_rb
    refuses(/no main.rb/, "build")
  end

  def test_clean_removes_what_was_built_and_no_more
    File.write(path("main.rb"), "")
    FileUtils.mkdir_p([path("build/pico2"), path("build/pico2-sim"), path("build/mine")])
    mspinel "clean"
    assert_equal %w[mine], Dir.children(path("build"))
    Dir.rmdir(path("build/mine"))
    mspinel "clean"

    refute_path_exists path("build")
  end
end

class BuildTest < CLITest
  def setup
    super
    File.write(path("main.rb"), "")
  end

  def image = calls.last.find { |a| a.start_with?("ghcr.io/", "local/") }

  def test_the_default_board
    mspinel "build"

    assert_equal "ghcr.io/yuuu/mspinel:#{MSpinel::VERSION}-pico-sdk", image
    assert_includes calls.last, "-DMSPINEL_BOARD=pico2"
    assert_includes calls.last, "-DMSPINEL_USB_CONSOLE=ON"
    assert_path_exists path("build/pico2")
  end

  def test_the_projects_board_and_the_options_over_it
    File.write(path(".mspinel-board"), "xiao_esp32s3\n")
    mspinel "build"

    assert_equal "ghcr.io/yuuu/mspinel:#{MSpinel::VERSION}-esp-idf", image
    assert_includes calls.last, "/project/build/xiao_esp32s3"

    mspinel "build", "--board", "pico2_w"

    assert_includes calls.last, "-DMSPINEL_BOARD=pico2_w"
    assert_equal %w[pico2_w xiao_esp32s3], Dir.children(path("build")).sort
    assert_equal "xiao_esp32s3\n", File.read(path(".mspinel-board"))
  end

  def test_a_board_file_with_another_name
    File.write(path(".mspinel-board"), "pico3\n")

    refuses(/no such board: pico3/, "build")
  end

  def test_the_images_named_by_the_environment
    ENV["MSPINEL_RELEASE_PICO_IMAGE"] = "local/pico:ci"
    ENV["MSPINEL_RELEASE_ESP_IMAGE"] = "local/esp:ci"
    mspinel "build"

    assert_equal "local/pico:ci", image
    mspinel "build", "--board", "xiao_esp32s3"

    assert_equal "local/esp:ci", image
  end

  def test_an_image_that_is_not_here_is_pulled_first
    File.write(File.join(@fake, "absent"), "")
    mspinel "build"

    assert_equal ["pull", "ghcr.io/yuuu/mspinel:#{MSpinel::VERSION}-pico-sdk"], calls.first
    assert_equal "run", calls.last.first
  end

  def test_another_image_starts_the_build_directory_anew
    mspinel "build"
    File.write(path("build/pico2/old.o"), "")
    mspinel "build"

    assert_path_exists path("build/pico2/old.o")
    File.write(File.join(@fake, "id"), "sha256:two\n")
    mspinel "build"

    refute_path_exists path("build/pico2/old.o")
  end

  def test_path_dependencies_are_mounted
    FileUtils.mkdir_p(path("app"))
    FileUtils.mkdir_p(path("rover"))
    File.write(path("app/main.rb"), "")
    File.write(path("app/spin.toml"), "[dependencies]\nrover = { path = \"../rover\" }\n")
    mspinel "build"

    assert_includes calls.last, "-DMSPINEL_DEPS="
    capture_io { MSpinel::CLI.new.run(["-C", path("app"), "build"]) }

    assert_includes calls.last, "#{path("rover")}:/project-deps/rover:ro"
    assert_includes calls.last, "-DMSPINEL_DEPS=/project-deps"
  end

  def test_the_projects_sdkconfig_defaults
    File.write(path("sdkconfig.defaults"), "")
    mspinel "build", "--board", "xiao_esp32s3"

    assert_includes calls.last, "-DSDKCONFIG_DEFAULTS=/opt/mspinel/ports/esp-idf/sdkconfig.defaults;/project/sdkconfig.defaults"
  end

  def test_sim
    mspinel "sim", "7", "--", "-i2c-preset", "0:bme280@0x76"

    assert_includes calls[0], "-DMSPINEL_USB_CONSOLE=OFF"
    assert_includes calls[1], "build/pico2-sim/main/mspinel.elf"
    assert_equal %w[-seconds 7 -wall-timeout 7s -i2c-preset 0:bme280@0x76], calls[1].last(6)
    refuses(/not a number/, "sim", "soon")
    refuses(/not a number/, "sim", "0")
    refuses(/no arguments/, "sim", "--board", "xiao_esp32s3", "--", "-x")
  end

  def test_a_build_that_fails
    File.write(File.join(@fake, "fail"), "")

    refuses(/failed in the image/, "build")
  end

  def test_what_needs_a_build
    refuses(/run mspinel build first/, "size")
    refuses(/run mspinel build first/, "addr2line", "0x10000000")
  end

  def test_menuconfig_is_an_esp32s
    refuses(/not an ESP32/, "menuconfig")
  end

  def test_arguments_nothing_takes
    refuses(/too many arguments/, "build", "examples/hello")
    refuses(/invalid option/, "build", "--target", "esp32")
    refuses(/unknown command/, "frobnicate")
  end

  def test_c_of_a_task_there_is_not
    refuses(%r{no tasks/worker.rb}, "c", "worker")
  end
end
