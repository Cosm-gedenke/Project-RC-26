#ifndef APP_H

#include <sys/socket.h>
#include <arpa/inet.h>
int run(sockaddr_in dsip, sockaddr_in urip, int debug);
#endif
