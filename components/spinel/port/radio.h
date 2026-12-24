/* The CYW43439 of a Pico 2 W: its driver, set up once for whichever of the
   packages asks first (network, led). A board without one answers
   PICO_ERROR_NOT_FOUND. */
#ifndef RPSPINEL_RADIO_H
#define RPSPINEL_RADIO_H

/* Starts lwIP and the driver, which loads the chip's firmware the first
   time (a second or so). Answers PICO_OK or an error. */
int rpspinel_radio_init(void);

#endif
