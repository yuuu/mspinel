/* The contract of the i2c package: i2c.rb binds these, and each port
   (ports/<sdk>/i2c.c) implements them. Errors: mspinel_err.h. */
#ifndef MSPINEL_I2C_H
#define MSPINEL_I2C_H

/* mspinel_i2c_unit_for: any unit will do */
#define MSPINEL_I2C_ANY_UNIT -1
/* and its answers when none does */
#define MSPINEL_I2C_NO_UNIT  -1
#define MSPINEL_I2C_BAD_PINS -2
/* mspinel_i2c_probe: nothing answered (not an error, nor any SDK's code) */
#define MSPINEL_I2C_NO_DEVICE 1

/* The unit to open on pins scl and sda: unit itself, or for
   MSPINEL_I2C_ANY_UNIT the one the chip wires them to, or its default where
   it routes any pin. MSPINEL_I2C_NO_UNIT when the chip lacks unit,
   MSPINEL_I2C_BAD_PINS when it cannot have those pins. */
int mspinel_i2c_unit_for(int unit, int scl, int sda);

/* The unit on SCL and SDA at frequency Hz, with the internal pull-ups on
   (weak: a bus faster than 100 kHz wants external ones). One that was open
   is set up again. */
int mspinel_i2c_open(int unit, int scl, int sda, int frequency);

/* S, addr W, the len bytes of data, P */
int mspinel_i2c_write(int unit, int addr, const char *data, int len, int timeout_ms);

/* With out_len 0: S, addr R, len bytes into buf, P. Otherwise the out_len
   bytes of out are written first and a repeated start comes before the
   read: S, addr W, out, Sr, addr R, len bytes, P. */
int mspinel_i2c_read(int unit, int addr, const char *out, int out_len, void *buf, int len, int timeout_ms);

/* 0 when a device answers addr with an ACK, MSPINEL_I2C_NO_DEVICE when none
   does. A controller that cannot send an address alone reads a byte. */
int mspinel_i2c_probe(int unit, int addr, int timeout_ms);

#endif
