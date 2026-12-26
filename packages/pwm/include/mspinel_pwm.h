/* The contract of the pwm package: pwm.rb binds these, and each port
   (ports/<sdk>/pwm.c) implements them. What limits the outputs (how many,
   which frequencies at once) differs from chip to chip, so a call that
   fails leaves its reason, for a message, in mspinel_reason()
   (mspinel_err.h). */
#ifndef MSPINEL_PWM_H
#define MSPINEL_PWM_H

/* A channel for pin, not started yet; negative when it can have none, the
   reason to be read after "GPIO<pin> ". */
int mspinel_pwm_open(int pin);

/* Stops channel, low, and gives it back. */
void mspinel_pwm_close(int channel);

/* Starts channel at freq Hz with duty a fraction from 0 to 1, or changes
   them while it runs. freq 0 stops it, low, and so may a frequency it
   cannot have (mspinel_pwm_running tells). 0, or not, with the reason. */
int mspinel_pwm_set(int channel, int freq, double duty);

int mspinel_pwm_running(int channel);

#endif
