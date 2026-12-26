/* The contract of the led package. led.rb binds the first function, which
   led.c has for every port, by the gpio package; a port
   (ports/<sdk>/led.c) implements the second. A call that fails leaves its
   reason, for a message, in mspinel_reason() (mspinel_err.h). */
#ifndef MSPINEL_LED_H
#define MSPINEL_LED_H

/* a board's LED_PIN (boards/<name>/board.rb) that is no GPIO */
#define MSPINEL_LED_ON_RADIO -1 /* one of the Wi-Fi chip's pins */
#define MSPINEL_LED_NONE     -2

/* Lights the LED on pin, which lit_level (0 or 1) lights, or puts it out;
   the first call sets the pin up. 0, or an error. */
int mspinel_led_put(int pin, int lit_level, int on);

/* The same for the LED behind the Wi-Fi chip, whose driver the first call
   starts. */
int mspinel_led_radio_put(int on);

#endif
