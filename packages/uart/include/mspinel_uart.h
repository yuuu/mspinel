/* The contract of the uart package: uart.rb binds these, and each port
   (ports/<sdk>/uart.c) implements them. Errors: mspinel_err.h. */
#ifndef MSPINEL_UART_H
#define MSPINEL_UART_H

/* parity, and flow control (NONE or RTSCTS) */
#define MSPINEL_UART_NONE   0
#define MSPINEL_UART_EVEN   1
#define MSPINEL_UART_ODD    2
#define MSPINEL_UART_RTSCTS 3

/* The units are 0 to this less one; 0 is the console's. */
int mspinel_uart_port_count(void);

/* Sets the unit up unless it is already, with a receive buffer of its own
   in software. */
int mspinel_uart_open(int unit);

/* 5 to 8 data bits, 1 or 2 stop bits. What is queued goes out first. */
int mspinel_uart_config(int unit, int baudrate, int data_bits, int stop_bits, int parity, int flow_control);

/* A pin below 0 is left as it is. */
int mspinel_uart_set_pin(int unit, int txd, int rxd, int rts, int cts);

/* Waits until all len bytes are in the hardware FIFO and answers len, or
   below 0. */
int mspinel_uart_write(int unit, const char *data, int len);

/* Waits until len bytes have come and answers len, or below 0. */
int mspinel_uart_read(int unit, void *buf, int len);

/* the bytes the receive buffer holds, or below 0 */
int mspinel_uart_available(int unit);

/* Waits until everything queued has gone out on the line. */
int mspinel_uart_flush(int unit);

/* Drops what has come in. */
int mspinel_uart_clear_rx(int unit);

/* A break: once everything queued has gone out, TXD is held low for us
   microseconds. */
int mspinel_uart_send_break(int unit, int us);

#endif
