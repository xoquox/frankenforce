#include "udp.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#if defined(FF_SDL_NET)
#include <SDL_net.h>
struct FFUdp {
  UDPsocket socket;
  UDPpacket *packet;
};
static unsigned users;
FFUdp *ff_udp_open(uint16_t port) {
  if (!users && SDLNet_Init() < 0)
    return NULL;
  users++;
  FFUdp *s = calloc(1, sizeof *s);
  if (!s) {
    if (!--users)
      SDLNet_Quit();
    return NULL;
  }
  s->socket = SDLNet_UDP_Open(port);
  s->packet = SDLNet_AllocPacket(1500);
  if (!s->socket || !s->packet) {
    ff_udp_close(s);
    return NULL;
  }
  return s;
}
void ff_udp_close(FFUdp *s) {
  if (!s)
    return;
  if (s->packet)
    SDLNet_FreePacket(s->packet);
  if (s->socket)
    SDLNet_UDP_Close(s->socket);
  free(s);
  if (!--users)
    SDLNet_Quit();
}
bool ff_udp_resolve(FFAddress *out, const char *host, uint16_t port) {
  IPaddress a;
  if (SDLNet_ResolveHost(&a, host, port) < 0)
    return false;
  *out = (FFAddress){a.host, a.port};
  return true;
}
int ff_udp_send(FFUdp *s, const void *data, int size, FFAddress address) {
  UDPpacket p;
  memset(&p, 0, sizeof p);
  p.data = (Uint8 *)data;
  p.len = p.maxlen = size;
  p.address.host = address.host;
  p.address.port = address.port;
  return SDLNet_UDP_Send(s->socket, -1, &p) == 1 ? size : -1;
}
int ff_udp_receive(FFUdp *s, void *data, int size, FFAddress *from) {
  if (SDLNet_UDP_Recv(s->socket, s->packet) != 1)
    return -1;
  if (s->packet->len > size)
    return -1;
  memcpy(data, s->packet->data, (size_t)s->packet->len);
  *from = (FFAddress){s->packet->address.host, s->packet->address.port};
  return s->packet->len;
}
#else
#if defined(_WIN32)
#ifndef _WIN32_WINNT
#define _WIN32_WINNT 0x0500
#endif
#include <winsock2.h>
typedef SOCKET SocketHandle;
typedef int SocketLength;
#define BAD_SOCKET INVALID_SOCKET
#else
#include <arpa/inet.h>
#include <fcntl.h>
#include <netdb.h>
#include <sys/socket.h>
#include <unistd.h>
typedef int SocketHandle;
typedef socklen_t SocketLength;
#define BAD_SOCKET (-1)
#endif
struct FFUdp {
  SocketHandle socket;
};
FFUdp *ff_udp_open(uint16_t port) {
#if defined(_WIN32)
  WSADATA data;
  if (WSAStartup(MAKEWORD(2, 2), &data))
    return NULL;
#endif
  FFUdp *s = malloc(sizeof *s);
  if (!s) {
#if defined(_WIN32)
    WSACleanup();
#endif
    return NULL;
  }
  s->socket = socket(AF_INET, SOCK_DGRAM, 0);
  if (s->socket == BAD_SOCKET) {
    ff_udp_close(s);
    return NULL;
  }
#if defined(_WIN32)
  u_long nonblocking = 1;
  int result = ioctlsocket(s->socket, FIONBIO, &nonblocking);
#else
  int result = fcntl(s->socket, F_SETFL, O_NONBLOCK);
#endif
  struct sockaddr_in a;
  memset(&a, 0, sizeof a);
  a.sin_family = AF_INET;
  a.sin_port = htons(port);
  a.sin_addr.s_addr = htonl(INADDR_ANY);
  if (result < 0 || bind(s->socket, (struct sockaddr *)&a, sizeof a) < 0) {
    ff_udp_close(s);
    return NULL;
  }
  return s;
}
void ff_udp_close(FFUdp *s) {
  if (!s)
    return;
  if (s->socket != BAD_SOCKET) {
#if defined(_WIN32)
    closesocket(s->socket);
#else
    close(s->socket);
#endif
  }
  free(s);
#if defined(_WIN32)
  WSACleanup();
#endif
}
bool ff_udp_resolve(FFAddress *out, const char *host, uint16_t port) {
#if defined(_WIN32)
  /* getaddrinfo is not a Windows 2000 system API. */
  struct hostent *entry = gethostbyname(host);
  if (!entry || entry->h_addrtype != AF_INET || entry->h_length != 4)
    return false;
  memcpy(&out->host, entry->h_addr_list[0], 4);
#else
  struct addrinfo hints, *result;
  memset(&hints, 0, sizeof hints);
  hints.ai_family = AF_INET;
  hints.ai_socktype = SOCK_DGRAM;
  if (getaddrinfo(host, NULL, &hints, &result))
    return false;
  out->host = ((struct sockaddr_in *)result->ai_addr)->sin_addr.s_addr;
  freeaddrinfo(result);
#endif
  out->port = htons(port);
  return true;
}
static struct sockaddr_in native_address(FFAddress a) {
  struct sockaddr_in out;
  memset(&out, 0, sizeof out);
  out.sin_family = AF_INET;
  out.sin_port = a.port;
  out.sin_addr.s_addr = a.host;
  return out;
}
int ff_udp_send(FFUdp *s, const void *data, int size, FFAddress address) {
  struct sockaddr_in a = native_address(address);
  return (int)sendto(s->socket, (const char *)data, size, 0,
                     (struct sockaddr *)&a, sizeof a);
}
int ff_udp_receive(FFUdp *s, void *data, int size, FFAddress *from) {
  struct sockaddr_in a;
  SocketLength length = sizeof a;
  int count = (int)recvfrom(s->socket, (char *)data, size, 0,
                            (struct sockaddr *)&a, &length);
  if (count >= 0)
    *from = (FFAddress){a.sin_addr.s_addr, a.sin_port};
  return count;
}
#endif
