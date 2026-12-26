/* The contract of the pulse_counter package: pulse_counter.rb binds these,
   and each port (ports/<sdk>/pulse_counter.c) implements them. */
#ifndef MSPINEL_PULSE_COUNTER_H
#define MSPINEL_PULSE_COUNTER_H

/* A counter of the edges of both phases (x4) on pin_a and pin_b, started
   from 0: up while A leads B. Pulses shorter than glitch_ns are left out as
   well as the chip can (0: none are). Negative when it cannot be had, with
   the reason in mspinel_reason() (mspinel_err.h). It is taken until the
   chip restarts. */
int mspinel_pulse_counter_open(int pin_a, int pin_b, int glitch_ns, int pull_up);

/* The count since the start or the last clear, 32 bits wide; 0 for a
   counter there is not. */
int mspinel_pulse_counter_count(int counter);

int mspinel_pulse_counter_clear(int counter);

#endif
