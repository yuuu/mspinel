/* Shared by the host stubs: the codes they answer, as the Pico SDK defines
   them (pico/error.h), and the bytes a stub records. */
#ifndef RPSPINEL_HOST_STUB_H
#define RPSPINEL_HOST_STUB_H

#define PICO_OK                           0
#define PICO_ERROR_GENERIC                -1
#define PICO_ERROR_TIMEOUT                -2
#define PICO_ERROR_INVALID_ARG            -5
#define PICO_ERROR_INSUFFICIENT_RESOURCES -9
#define PICO_ERROR_INVALID_STATE          -12
#define PICO_ERROR_NOT_FOUND              -17
#define PICO_ERROR_RESOURCE_IN_USE        -21

/* the most bytes a stub keeps of one call */
#define STUB_BYTES 256

#endif
