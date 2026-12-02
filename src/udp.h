#ifndef FRANKENFORCE_UDP_H
#define FRANKENFORCE_UDP_H
#include "types.h"
#include <stdbool.h>
typedef struct {
  uint32_t host;
  uint16_t port;
} FFAddress; /* network byte order */
typedef struct FFUdp FFUdp;
FFUdp *ff_udp_open(uint16_t port);
void ff_udp_close(FFUdp *socket);
bool ff_udp_resolve(FFAddress *address, const char *host, uint16_t port);
int ff_udp_send(FFUdp *socket, const void *data, int size, FFAddress address);
int ff_udp_receive(FFUdp *socket, void *data, int size, FFAddress *from);
#endif
