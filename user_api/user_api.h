
#ifndef USER_API_H
#define USER_API_H

#include <arpa/inet.h>
#include <sys/epoll.h>
#define MAX_FILENAME 24

#define PASSWORD_LEN 8
#define UUID_LEN 6
int login(struct sockaddr_in dsip, struct sockaddr_in urip, char* token,
          int debug, int udp_sock, char* uuid, char* password);
int publish(struct sockaddr_in dsip, int udp_sock, char* input, char* uuid,
            char* password, int debug);
int remove_file(struct sockaddr_in dsip, int udp_sock, char* token, char* uuid,
                char* password, int debug);
int list(struct sockaddr_in dsip, int udp_sock, int debug);

int versions(struct sockaddr_in dsip, struct sockaddr_in urip, char* token, int debug);

// FIXME to implement
int where(struct sockaddr_in dsip, char* token, int debug);

// FIXME to implement
int get(struct sockaddr_in dsip, char* token, int debug);

int unregister(struct sockaddr_in dsip, int udp_sock, char* uuid,
               char* password, int debug);
int logout(struct sockaddr_in dsip, int udp_sock, char* uuid, char* password,
           int debug);

int exit_app(int debug);

int invalid_filename(char* file);
#endif
