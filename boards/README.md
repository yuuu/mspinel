# Boards

`BOARD=<name>` builds for `boards/<name>/`:

- `board.json`: what the build needs. `port` is the SDK (`ports/<port>/`)
  and `chip` the chip; a board of the Pico SDK also has `pico_board`, its
  name there.
- `board.rb`: what is where on the board, for `require "board"`. A program
  that takes its pins from it runs on every board as it is.

To add a board, copy the nearest one, and list it in
`cli/lib/mspinel/board.rb`, where the Rakefile and the `mspinel` command
look it up (`rake test:cli` holds the two together). Every `board.rb` defines the same
constants:

| Constant | |
|---|---|
| `NAME`, `CHIP` | the board's and the chip's name, to print |
| `LED_PIN` | the GPIO of the board's own LED; -1 for one on the Wi-Fi chip, -2 for none (`packages/led/include/mspinel_led.h`) |
| `LED_LIT` | the level that lights it, 0 or 1 |
| `I2C_SDA`, `I2C_SCL` | |
| `SPI_SCK`, `SPI_COPI`, `SPI_CIPO`, `SPI_CS` | |
| `UART_UNIT`, `UART_TXD`, `UART_RXD` | a UART other than the console's |
| `PIN_A`, `PIN_B` | two pins side by side for anything else: a button, an encoder |
