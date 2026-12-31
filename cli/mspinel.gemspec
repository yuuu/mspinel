# frozen_string_literal: true

require_relative "lib/mspinel/version"

Gem::Specification.new do |spec|
  spec.name = "mspinel"
  spec.version = MSpinel::VERSION
  spec.authors = ["Yuhei Okazaki"]
  spec.summary = "Build Ruby programs for the RP2350 and the ESP32-S3 with Spinel, and flash them"
  spec.description = <<~TEXT
    The mspinel command creates a project (a main.rb), builds it into
    firmware in the mspinel Docker images (the Pico SDK or ESP-IDF, plus the
    Spinel AOT compiler), runs it on an emulated chip, and writes it to a
    board over USB from the host.
  TEXT
  spec.homepage = "https://github.com/yuuu/mspinel"
  spec.license = "MIT"
  spec.required_ruby_version = ">= 3.2"
  spec.metadata = {
    "source_code_uri" => "https://github.com/yuuu/mspinel/tree/main/cli",
    "rubygems_mfa_required" => "true"
  }

  spec.files = Dir["lib/**/*.rb", "exe/*", "README.md", "LICENSE"]
  spec.bindir = "exe"
  spec.executables = ["mspinel"]
  spec.require_paths = ["lib"]

  spec.add_dependency "esp_flash", "~> 0.1"
end
