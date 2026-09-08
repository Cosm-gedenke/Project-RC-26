#include <netinet/in.h>
#include <limits.h>
#include <string.h>
#include <stdio.h>
#include <sys/socket.h>
#include <arpa/inet.h>
#include "../user_api/user_api.h"
/// function that runs the user client, it takes in three inputs
// the directory server address information, including socket, through the socket_addr
// the user client socketaddr information, currently only utilizes the port, however
// might be relevant if we want to run a peer-to-peer server eventually
// debug, it debugs, 1 debugs
int run(struct sockaddr_in dsip, struct sockaddr_in urip, int debug) {
  char input[LINE_MAX];
  while (1) {
    printf(" input your command, your options are:\n login: logs your user in with your UID\n unregister: removes your user from the database? I don't know how it's implemented.\n logout: logs your account out\n exit: exits the application\n");
    fgets(input, sizeof(input), stdin);
    // removes trailing input \n
    input[strcspn(input, "\n")] = '\0';

    if (debug == 1) {
      printf("this is what you have inputted \n {%s}\n", input);
    }
    char *token = strtok(input, " ");
    while (token != NULL) {

        if (debug == 1) {
          printf("this is one param being read: %s", token);
        }

        if (strcmp(token, "login") == 0) {
          if (debug == 1) {
            printf("logging in");
          }

          token = strtok(NULL, " ");
          login(token);
          break;
          
        }
        
        else if (strcmp(token, "unregister") == 0) {
          if (debug == 1) {
            printf("unregistering");
          }

          unregister();
          break;
        }
        
        else if (strcmp(token, "logout") == 0) {
          if (debug == 1) {
            printf("logging out");
          }
          
          logout();
          break;
        }
        
        else if (strcmp(token, "exit") == 0) {
          if (debug == 1) {
            printf("exitting");
          }
          exit();
          break;
        }

    }
  }
}
