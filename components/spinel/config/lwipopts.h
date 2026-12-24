/* lwIP for Spinel's sockets: its own thread (NO_SYS 0) and the socket API,
   memory from the firmware's heap (port/heap.c), IPv4. */
#ifndef LWIPOPTS_H
#define LWIPOPTS_H

/* threads; the core lock is the SDK's (pico_lwip_freertos) */
#define NO_SYS                    0
#define LWIP_TCPIP_CORE_LOCKING   1
#define TCPIP_THREAD_NAME         "lwip"
#define TCPIP_THREAD_STACKSIZE    4096
#define TCPIP_THREAD_PRIO         8
#define DEFAULT_THREAD_STACKSIZE  2048
#define DEFAULT_THREAD_PRIO       8
#define TCPIP_MBOX_SIZE           16
#define DEFAULT_TCP_RECVMBOX_SIZE 16
#define DEFAULT_UDP_RECVMBOX_SIZE 16
#define DEFAULT_RAW_RECVMBOX_SIZE 8
#define DEFAULT_ACCEPTMBOX_SIZE   8
#define SYS_LIGHTWEIGHT_PROT      1
/* recv and send on one socket from two tasks, close from a third */
#define LWIP_NETCONN_FULLDUPLEX     0
#define LWIP_NETCONN_SEM_PER_THREAD 0

/* sockets: descriptors from 4 (port/fd.h), errno the C library's */
/* and O_NONBLOCK too, which lwIP would define as a value of its own */
#ifndef __ASSEMBLER__
#include <fcntl.h>
#endif
#define LWIP_SOCKET                 1
#define LWIP_NETCONN                1
#define LWIP_COMPAT_SOCKETS         0
#define LWIP_POSIX_SOCKETS_IO_NAMES 0
#define LWIP_SOCKET_OFFSET          4
#define LWIP_SOCKET_SELECT          1
#define LWIP_SOCKET_POLL            1
#define LWIP_TIMEVAL_PRIVATE        0
#define LWIP_ERRNO_STDINCLUDE       1
#define LWIP_SO_RCVTIMEO            1
#define LWIP_SO_SNDTIMEO            1
#define LWIP_SO_RCVBUF              1
#define LWIP_SO_LINGER              1
#define SO_REUSE                    1
#define LWIP_TCP_KEEPALIVE          1
#define RECV_BUFSIZE_DEFAULT        (8 * TCP_MSS)

/* memory: nothing is set aside until a program opens a socket */
#define MEM_LIBC_MALLOC         1
#define MEMP_MEM_MALLOC         1
#define MEM_ALIGNMENT           4
#define MEMP_NUM_NETCONN        12
#define MEMP_NUM_TCP_PCB        12
#define MEMP_NUM_TCP_PCB_LISTEN 6
#define MEMP_NUM_UDP_PCB        8
#define PBUF_POOL_SIZE          24

#define LWIP_ARP           1
#define LWIP_ETHERNET      1
#define LWIP_ICMP          1
#define LWIP_RAW           1
#define LWIP_IPV4          1
#define LWIP_IPV6          0
#define LWIP_DHCP          1
#define LWIP_DNS           1
#define LWIP_TCP           1
#define LWIP_UDP           1
#define TCP_MSS            1460
#define TCP_WND            (8 * TCP_MSS)
#define TCP_SND_BUF        (8 * TCP_MSS)
#define TCP_SND_QUEUELEN   ((4 * (TCP_SND_BUF) + (TCP_MSS - 1)) / (TCP_MSS))
#define MEMP_NUM_TCP_SEG   TCP_SND_QUEUELEN
#define TCP_LISTEN_BACKLOG 1

/* 127.0.0.1, and an interface's own address, reach this chip */
#define LWIP_HAVE_LOOPIF           1
#define LWIP_NETIF_LOOPBACK        1
#define LWIP_NETIF_STATUS_CALLBACK 1
#define LWIP_NETIF_LINK_CALLBACK   1
#define LWIP_NETIF_HOSTNAME        1
#define LWIP_NETIF_TX_SINGLE_PBUF  1

#define LWIP_STATS            0
#define LWIP_CHKSUM_ALGORITHM 3

/* These headers reach Spinel's runtime too (port/sys/socket.h), which
   is compiled without the SDK's: what arch/cc.h would take from the SDK
   goes through two functions of port/sockets.c. */
#include <stdint.h>
#ifdef __cplusplus
extern "C" {
#endif
void rpspinel_lwip_assert(const char *message) __attribute__((noreturn));
uint32_t rpspinel_lwip_rand(void);
#ifdef __cplusplus
}
#endif
#define LWIP_PLATFORM_ASSERT(x) rpspinel_lwip_assert(x)
#define LWIP_RAND()             rpspinel_lwip_rand()

#endif
