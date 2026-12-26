/* The contract of the gpio package: gpio.rb binds these, and each port
   (ports/<sdk>/gpio.c) implements them. Errors: mspinel_err.h. */
#ifndef MSPINEL_GPIO_H
#define MSPINEL_GPIO_H

/* a mode is one bit or both */
#define MSPINEL_GPIO_IN     1
#define MSPINEL_GPIO_OUT    2
#define MSPINEL_GPIO_IN_OUT 3

#define MSPINEL_GPIO_PULL_NONE 0
#define MSPINEL_GPIO_PULL_UP   1
#define MSPINEL_GPIO_PULL_DOWN 2

/* Sets pin up afresh: what it was before, its pulls too, is forgotten. A
   pin, mode or pull there is not answers an error. */
int mspinel_gpio_setup(int pin, int mode, int pull);
int mspinel_gpio_write(int pin, int level);
/* 0 or 1; 0 for a pin there is not */
int mspinel_gpio_read(int pin);

#endif
