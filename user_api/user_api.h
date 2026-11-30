
#ifndef USER_API_H
#define USER_API_H

#include <arpa/inet.h>
// #include <sys/epoll.h>
#define MAX_FILENAME 24
#define MAX_FILE_SIZE 10000000  // 10 MB, Fsize limit from the statement
#define MAX_PEER_LIST 10

#define PASSWORD_LEN 8
#define UUID_LEN 6

#define MAX_LABEL 20     // label: 1-20 letters, digits, - and _
#define TIME_LEN 15      // publication_time: YYYYMMDD-HHMMSS
#define MAX_VERSIONS 50  // most versions kept from one VRS reply

/** one entry of a VRS reply: a user publishing a given file */
typedef struct version {
    char uid[UUID_LEN + 1];
    long fsize;
    char label[MAX_LABEL + 1];
    char time[TIME_LEN + 1];
    int available;  // 1 if AVL (user online), 0 if NAV
} version;

int login(struct sockaddr_in dsip, struct sockaddr_in urip, char* token,
          int debug, int udp_sock, char* uuid, char* password);
int publish(struct sockaddr_in dsip, int udp_sock, char* input, char* uuid,
            char* password, int debug);
int remove_file(struct sockaddr_in dsip, int udp_sock, char* token, char* uuid,
                char* password, int debug);
int list(struct sockaddr_in dsip, int udp_sock, int debug);

int versions(struct sockaddr_in dsip, struct sockaddr_in urip, char* token,
             int debug);

int get(struct sockaddr_in dsip, int udp_sock, struct sockaddr_in urip,
        char* filename, int debug);

int unregister(struct sockaddr_in dsip, int udp_sock, char* uuid,
               char* password, int debug);
int logout(struct sockaddr_in dsip, int udp_sock, char* uuid, char* password,
           int debug);

int exit_app(int debug);

int invalid_filename(char* file);

int receive_file_tcp(int sock, char* filename, int debug);
#endif
