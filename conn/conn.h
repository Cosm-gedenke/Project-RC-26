#ifndef CONN_H
#include <arpa/inet.h>
extern const int MESSAGE_SIZE;
int open_port_udp(int debug);

int open_port_tcp(struct sockaddr_in urip, int debug);

int send_message_udp(struct sockaddr_in dsip, int udp_sock, char* msg,
                     int debug);

int receive_msg_udp(struct sockaddr_in dsip, int udp_sock, char* msg,
                    int debug);

int send_message_tcp(struct sockaddr_in dsip, int tcp_sock, char* msg,
                     int debug);

int receive_message_tcp(struct sockaddr_in dsip, int tcp_sock, char* msg,
                        int debug);

#endif
