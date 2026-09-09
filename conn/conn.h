#ifndef CONN_H
#include <arpa/inet.h>
int open_port_udp(int debug);
int open_port_tcp(struct sockaddr_in urip, int debug);
#endif
