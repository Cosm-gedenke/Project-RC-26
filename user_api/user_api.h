
#ifndef USER_API_H
#define USER_API_H

#include <arpa/inet.h>
#include <sys/epoll.h>
#define MAX_FILENAME 24
#define MAX_PEER_LIST 10

#define PASSWORD_LEN 8
#define UUID_LEN 6

typedef struct peer {
    char UID[UUID_LEN+1];
    char filename[MAX_FILENAME + 1];
    int availabity;
    struct sockaddr_in peerip;
}peer;

typedef struct peer_list {
    peer list[MAX_PEER_LIST];
    int count;    
}peer_list;

int login(struct sockaddr_in dsip, struct sockaddr_in urip, char* token,
          int debug, int udp_sock, char* uuid, char* password);
int publish(struct sockaddr_in dsip, int udp_sock, char* input, char* uuid,
            char* password, int debug);
int remove_file(struct sockaddr_in dsip, int udp_sock, char* token, char* uuid,
                char* password, int debug);
int list(struct sockaddr_in dsip, int udp_sock, int debug);

int versions(struct sockaddr_in dsip, struct sockaddr_in urip, char* token, int debug);

// FIXME to implement
int where(struct sockaddr_in dsip, int udp_sock,  char* token, peer_list* peer_list, int debug);

int get(struct sockaddr_in urip, peer_list* peer_list, char* token, int debug);

int unregister(struct sockaddr_in dsip, int udp_sock, char* uuid,
               char* password, int debug);
int logout(struct sockaddr_in dsip, int udp_sock, char* uuid, char* password,
           int debug);

int exit_app(int debug);

int invalid_filename(char* file);
#endif
