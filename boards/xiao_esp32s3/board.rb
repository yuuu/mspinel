# Seeed Studio XIAO ESP32S3. The pins' names on the board are in brackets.
# PIN_A and PIN_B are the I2C pins too: use one or the other.
module Board
  NAME = "Seeed Studio XIAO ESP32S3"
  CHIP = "ESP32-S3"

  LED_PIN = 21 # the orange USER LED
  LED_LIT = 0

  I2C_SDA = 5    # (D4)
  I2C_SCL = 6    # (D5)
  SPI_CS = 4     # (D3)
  SPI_SCK = 7    # (D8)
  SPI_CIPO = 8   # (D9)
  SPI_COPI = 9   # (D10)
  UART_UNIT = 1
  UART_RXD = 1   # (D0)
  UART_TXD = 2   # (D1)
  PIN_A = 5      # (D4)
  PIN_B = 6      # (D5)
end
