/* lwIP's start (sockets.c), which the first socket or the first network
   interface, whichever comes first, brings about. */
#ifndef RPSPINEL_NET_H
#define RPSPINEL_NET_H

/* Starts lwIP, with its thread, on the async_context the Wi-Fi driver
   shares; 0, or -1 with errno. Any call after the first does nothing. */
int rpspinel_net_init(void);
struct async_context;
/* that context, NULL before rpspinel_net_init */
struct async_context *rpspinel_net_context(void);

#endif
