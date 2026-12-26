# Raspberry Pi Pico 2 W. The pins' numbers on the board are in brackets.
module Board
  NAME = "Raspberry Pi Pico 2 W"
  CHIP = "RP2350"

  LED_PIN = -1 # on the Wi-Fi chip
  LED_LIT = 1

  I2C_SDA = 4    # (6)
  I2C_SCL = 5    # (7)
  SPI_CIPO = 16  # (21)
  SPI_CS = 17    # (22)
  SPI_SCK = 18   # (24)
  SPI_COPI = 19  # (25)
  UART_UNIT = 1
  UART_TXD = 8   # (11)
  UART_RXD = 9   # (12)
  PIN_A = 14     # (19)
  PIN_B = 15     # (20)
end
