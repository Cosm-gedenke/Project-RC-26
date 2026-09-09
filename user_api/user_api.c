#include "user_api.h"
#include <arpa/inet.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
const int MESSAGE_SIZE = 30;
//FIXME to implement
int login(struct sockaddr_in dsip, char* input, int debug, int udp_sock) {
  if ( debug == 1) {
    printf(" now entered into logging in function, this is your respective UID input:\n {%s}", input);
  }
  //FIXME implement char by char numeric verification, I had no patience
  if (strlen(input) != 6) {
    printf(" your UUID is not a six digit one, or not numeric please understand that's an invalid user!\n");
    return -1;
  }
  
  char* str1 = (char *)malloc(MESSAGE_SIZE);
  strcat(str1, input);
  input = strtok(NULL, " ");

  if ( debug == 1) {
    printf(" now entered into logging in function, this is your respective password input:\n {%s}", input);
  }
  //FIXME same here, but alphanumeric
  if (strlen(input) != 8) {
    printf(" your password is not a eight digit one, or not alphanumeric please understand that's an invalid user!\n");
    return -1;
  }
  char port[10];
  sprintf(port, "%d", dsip.sin_port);
  strcat(str1, port);
  // should send the message here, no server available yet though
  free(str1); 
  return 0;
}
//FIXME to implement
int publish(struct sockaddr_in dsip, char* file, int debug) {
  return 0;
}
//FIXME to implement
int remove_file(struct sockaddr_in dsip, char* file, int debug) {
  return 0;
}
//FIXME to implement
int list(struct sockaddr_in dsip, char* input, int debug) {
  return 0;
}
//FIXME to implement
int versions(struct sockaddr_in dsip, int debug) {
  return 0;
}
//FIXME to implement
int where(struct sockaddr_in dsip, char* input, int debug) {
  return 0;
}
//FIXME to implement
int get(struct sockaddr_in dsip, char* input, int debug) {
  return 0;
}
//FIXME to implement
int unregister(struct sockaddr_in dsip, int debug) {
  return 0;
}
//FIXME to implement
int logout(struct sockaddr_in dsip, int debug) {
  return 0;
}
//FIXME to implement
int exit_app(int debug) {
  return 0;
}
