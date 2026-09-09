#include <limits.h>
#include <string.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/socket.h>
#include <arpa/inet.h>
#include "../user_api/user_api.h"
#include "../conn/conn.h"

/** function that runs the user client, it takes in three inputs
the directory server address information, including socket, through the socket_addr
the user client socketaddr information, currently only utilizes the port, however
might be relevant if we want to run a peer-to-peer server eventually
 debug, it debugs, 1 debugs */
int run_app(struct sockaddr_in dsip, struct sockaddr_in urip, int debug) {
  char input[LINE_MAX];
  int udp_sock;
  int tcp_sock;
  // error message already done on the side of the function itself
  if ((udp_sock = open_port_udp(debug)) == -1) {
    exit(-1);
  }

  if ((tcp_sock = open_port_tcp(urip,debug)) == -1) {
    exit(-1);
  }
  
  while (1) {
    printf(" \ninput your command, your options are:\n login: logs your user in with your UID\n unregister: removes your user from the database? I don't know how it's implemented.\n logout: logs your account out\n exit: exits the application\n");
    fgets(input, sizeof(input), stdin);
    // removes trailing input \n
    input[strcspn(input, "\n")] = '\0';

    if (debug == 1) {
      printf("this is what you have inputted \n {%s}\n", input);
    }
    
    char *token = strtok(input, " ");
    while (token != NULL) {
        if (debug == 1) {
          printf("this is one param being read: %s\n", token);
        }

        if (strcmp(token, "login") == 0) {
          if (debug == 1) {
            printf("logging in...");
          }

          token = strtok(NULL, " ");
          login(dsip, token, debug, udp_sock);
          break;
          
        }
        
        else if (strcmp(token, "unregister") == 0) {
          if (debug == 1) {
            printf("unregistering...");
          }

          unregister(dsip,debug);
          break;
        }
        
        else if (strcmp(token, "logout") == 0) {
          if (debug == 1) {
            printf("logging out...");
          }
          
          logout(dsip, debug);
          break;
        }
        
        else if (strcmp(token, "exit") == 0) {
          if (debug == 1) {
            printf("exiting...");
          }
          exit_app(debug);
          break;
        }

        printf("the command isn't implemented or recognized :(");
        break;
    }
  }
}
