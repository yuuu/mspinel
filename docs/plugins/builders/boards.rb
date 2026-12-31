# The boards, for the drawings of their pins. What is on which pin comes
# from ../boards/<name>/board.rb, which the firmware is built with, so the
# drawings cannot disagree with it; where each pin is on the board, which
# the firmware does not know, from src/_data/board_layouts.yml.
class Builders::Boards < SiteBuilder
  SOURCE = File.expand_path("../../../boards", __dir__)

  # board.rb's constant => [the label drawn, its kind (the label's colour)]
  LABELS = {
    "I2C_SDA" => %w[SDA i2c], "I2C_SCL" => %w[SCL i2c],
    "SPI_CIPO" => %w[CIPO spi], "SPI_CS" => %w[CS spi], "SPI_SCK" => %w[SCK spi], "SPI_COPI" => %w[COPI spi],
    "UART_TXD" => %w[TXD uart], "UART_RXD" => %w[RXD uart],
    "PIN_A" => %w[A pin], "PIN_B" => %w[B pin]
  }.freeze

  # board.json's port => the SDK's name
  SDKS = { "pico-sdk" => "Pico SDK", "esp-idf" => "ESP-IDF" }.freeze

  Pin = Struct.new(:name, :label, :kind)
  Board = Struct.new(:id, :label, :chip, :sdk, :color, :led, :constants, :top, :bottom) do
    def gpio(constant) = "GPIO#{constants.fetch(constant)}"

    # how the LED is wired: :wifi (on the Wi-Fi chip), or lit :high or :low
    def led_wiring
      return :wifi if led.negative?

      constants.fetch("LED_LIT") == 1 ? :high : :low
    end

    # what each labelled pin is, in words
    def summary = LABELS.map { |constant, (label, _)| "#{label} #{gpio(constant)}" }.join(", ")
  end

  def build
    helper(:boards) { all }
    helper(:pin_windows) { |board, constants| windows(board, constants) }
  end

  def all
    layouts = site.data.board_layouts
    missing = Dir.children(SOURCE).select { |d| File.file?(File.join(SOURCE, d, "board.rb")) } - layouts.keys
    raise "src/_data/board_layouts.yml has no #{missing.join(", ")}" unless missing.empty?

    layouts.map { |id, layout| board(id, layout) }
  end

  # The part of each edge that holds the pins of these constants, 7 pins
  # wide, as [:top or :bottom, pins], with no other pin labelled
  def windows(board, constants, width: 7)
    wanted = constants.map { |c| board.constants.fetch(c).to_s }
    %i[top bottom].filter_map do |edge|
      pins = board[edge]
      at = pins.each_index.select { |i| wanted.include?(pins[i].name) }
      next if at.empty?

      first = ((at.min + at.max - width + 1) / 2).clamp(0, [pins.size - width, 0].max)
      [edge, pins[first, width].map { |pin| wanted.include?(pin.name) ? relabel(board, pin, constants) : Pin.new(pin.name) }]
    end
  end

  private

  def board(id, layout)
    constants = File.read(File.join(SOURCE, id, "board.rb"))
                    .scan(/^\s*([A-Z][A-Z0-9_]*)\s*=\s*(?:"([^"]*)"|(-?\d+))/)
                    .to_h { |name, text, number| [name, text || Integer(number)] }
    edges = %w[top bottom].map do |edge|
      layout[edge].to_s.split.map { |name| pin(name, constants, LABELS.keys) }
    end
    drawn = edges.flatten.map(&:name)
    lost = LABELS.keys.reject { |c| drawn.include?(constants.fetch(c).to_s) }
    raise "board_layouts.yml: #{id} has no pin for #{lost.join(", ")}" unless lost.empty?

    Board.new(id, layout.label, constants.fetch("CHIP"), sdk(id), layout.color, constants.fetch("LED_PIN"), constants, *edges)
  end

  def sdk(id) = SDKS.fetch(JSON.parse(File.read(File.join(SOURCE, id, "board.json"))).fetch("port"))

  def pin(name, constants, wanted)
    labels = wanted.select { |c| constants[c].to_s == name }.map { |c| LABELS.fetch(c) }
    Pin.new(name, labels.empty? ? nil : labels.map(&:first).join(" / "), labels.first&.last)
  end

  def relabel(board, pin, constants) = pin(pin.name, board.constants, constants)
end
