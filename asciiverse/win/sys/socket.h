/* Asciiverse, Windows only: <sys/socket.h> is Winsock (asciiverse/win/
   cow-win.h starts it and maps close() and fcntl(O_NONBLOCK) on sockets). */
#ifndef AV_WIN_SYS_SOCKET_H
#define AV_WIN_SYS_SOCKET_H
#include <stdint.h>
#include <winsock2.h>
#include <ws2tcpip.h>
typedef unsigned short in_port_t;
#endif
