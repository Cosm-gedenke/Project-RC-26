#include <stdio.h>
#include <sys/socket.h>
#include <string.h>
#include <unistd.h>
#include <libgen.h>
#include <stdlib.h>

#include <sys/stat.h>

#include "../user_api/user_api.h"
#include "../conn/conn.h"
// We are only allowing 10 concurrent connections at most
const int MAX_SIZE = 10;

const int MAX_MESSAGE_SIZE = 2048;



int invalid_file(char* token,char * path) {
  if (invalid_filename(token)) {
      return 1;
  }
      
  struct stat file_info;

  if (stat(path, &file_info) != 0) {
      return 1;
  }
  
  char *home = getenv("HOME");
  
  // FOR VERY big directories this will break

  char working_dir[FILENAME_MAX * 4];
  
  if (getcwd(working_dir, sizeof(working_dir)) != NULL) {
   } else {
       printf("getcwd() failed");
       return 1;
   }

  char check_path[FILENAME_MAX * 5];
  
  sprintf(check_path, "%s/files", working_dir);
  if (strcmp(dirname(path), check_path)) {
      printf("broooo stop hacking me broooo");
      return 2;
  }
  return 0;
}

void *server(void *urip) {
  struct sockaddr_in *server_urip = {};
  server_urip = (struct sockaddr_in *)urip;
  int server_sock = bind_server_tcp(*server_urip);
  
  while (1) {
      // establish connection to client/peer to peer tcp, we are the server.
      struct sockaddr_in clientaddr;
      socklen_t  addrlen = sizeof(clientaddr);

      int client_sock = accept(server_sock,(struct sockaddr *)&clientaddr, &addrlen);
      char* buffer = NULL;
      
      receive_message_tcp_server(client_sock, &buffer, 0);

      if (buffer == NULL) {
        sleep(1);
        continue;
      }

      char* token = strtok(buffer, " ");
      char msg[MESSAGE_SIZE];

      if (strncmp(token, "GET", 3) != 0) {
          sprintf(msg, "ERR");
          send_message_tcp(clientaddr,client_sock,msg,0);
      
      }

      token = strtok(NULL, " ");
      FILE* fptr;
      
      char path[FILENAME_MAX + 10];

      // we hold all our files in path inside files, notably, this is relevant for
      // protecting our server files
      sprintf(path, "./files/%s", token);
      int result = invalid_file(token,path);
      if (result== 1) {
          sprintf(msg, "ERR");
          send_message_tcp(clientaddr,client_sock,msg,0);
      }

      if (result==2) {
          char str[INET_ADDRSTRLEN];
          sprintf(msg, "ERR");
          printf("WARNING: logged the following attack: \n Buffer: %s\n IP address: %s", buffer, inet_ntop(AF_INET,&clientaddr.sin_addr,str,INET_ADDRSTRLEN ));
      }

      
  }
}
