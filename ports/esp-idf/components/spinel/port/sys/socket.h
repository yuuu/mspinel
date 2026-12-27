/* lwIP's sockets, and what Spinel's recvmsg looks for beside them: lwIP
   passes no descriptors */
#ifndef MSPINEL_SYS_SOCKET_H
#define MSPINEL_SYS_SOCKET_H
#include_next <sys/socket.h>
#ifndef SCM_RIGHTS
#define SCM_RIGHTS 1
#endif
#endif
