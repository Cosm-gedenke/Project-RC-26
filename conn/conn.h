#ifndef CONN_H
#include <arpa/inet.h>
// #include <sys/epoll.h>
#define MAX_FILE_SIZE 10000000  // 10 MB, Fsize limit from the statement

#define MAX_EVENTS 64
extern const int MESSAGE_SIZE;
int open_port_udp(int debug);

int open_port_tcp(struct sockaddr_in urip, int debug);

int send_message_udp(struct sockaddr_in dsip, int udp_sock, char* msg,
                     int debug);

int receive_msg_udp(struct sockaddr_in dsip, int udp_sock, char* msg,
                    int debug);

int connect_and_send_message_tcp(struct sockaddr_in addr, int tcp_sock,
                                 char* msg, int debug);

// sends msg over an already connected socket
int send_message_tcp(struct sockaddr_in addr, int tcp_sock, char* msg,
                     int debug);

int receive_message_tcp(int tcp_sock, char** msg, int debug);

int receive_message_tcp_server(int tcp_sock, char** msg, int debug);

int bind_server_tcp(struct sockaddr_in urip);

int read_exact(int sock, char* buf, size_t n);

int send_all(int sock, const char* buf, size_t len);
#endif
