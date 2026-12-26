/* The contract of the machine package: machine.rb binds these. machine.c
   has the first for every port, ports/<sdk>/machine.c the others. */
#ifndef MSPINEL_MACHINE_H
#define MSPINEL_MACHINE_H

void mspinel_machine_sleep(double seconds);

/* Restarts the chip, once the console has shown what was printed. */
void mspinel_machine_reset(void);

/* the board's own number in hexadecimal digits, as many as the chip gives */
const char *mspinel_machine_unique_id(void);

#endif
