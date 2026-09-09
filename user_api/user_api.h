
#ifndef USER_API_H
#define USER_API_H
#include <arpa/inet.h>
//FIXME to implement
int login(struct sockaddr_in dsip, char* token, int debug, int udp_sock);
//FIXME to implement
int publish(struct sockaddr_in dsip, char* token, int debug);
//FIXME to implement
int remove_file(struct sockaddr_in dsip, char* token, int debug);
//FIXME to implement
int list(struct sockaddr_in dsip, char* token, int debug);
//FIXME to implement
int versions(struct sockaddr_in dsip,int debug);
//FIXME to implement
int where(struct sockaddr_in dsip, char* token, int debug);
//FIXME to implement
int get(struct sockaddr_in dsip, char* token, int debug);
//FIXME to implement
int unregister(struct sockaddr_in dsip, int debug);
//FIXME to implement
int logout(struct sockaddr_in dsip, int debug);
//FIXME to implement
int exit_app(int debug);
#endif

