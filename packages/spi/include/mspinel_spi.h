/* The contract of the spi package: spi.rb binds these, and each port
   (ports/<sdk>/spi.c) implements them. Errors: mspinel_err.h. Units have
   the numbers the chip's manual gives them. */
#ifndef MSPINEL_SPI_H
#define MSPINEL_SPI_H

/* mspinel_spi_unit_for: any unit will do */
#define MSPINEL_SPI_ANY_UNIT -1
/* and its answers when none does */
#define MSPINEL_SPI_NO_UNIT -1
#define MSPINEL_SPI_BAD_PIN -2

/* The unit to open with its clock on pin sck: unit itself, or for
   MSPINEL_SPI_ANY_UNIT the one the chip wires the pin to, or its first
   where it routes any pin. MSPINEL_SPI_NO_UNIT when the chip lacks unit,
   MSPINEL_SPI_BAD_PIN when it cannot have that pin. */
int mspinel_spi_unit_for(int unit, int sck);

/* The unit on SCK, COPI and CIPO; a data pin below 0 is not used. One that
   was open is set up again. */
int mspinel_spi_open(int unit, int sck, int copi, int cipo);

/* The device: clock in Hz (the nearest below that the chip makes), SPI mode
   0 to 3, bit order, and the chip select driven low for each transfer (any
   pin; below 0: none, the program drives one itself). */
int mspinel_spi_device(int unit, int frequency, int mode, int lsb_first, int cs);

/* Clocks out the len bytes of tx while clocking len bytes into rx (NULL:
   they are dropped), with the chip select held throughout. Two programs on
   one unit take turns. */
int mspinel_spi_transfer(int unit, const char *tx, void *rx, int len);

#endif
