#include <pthread.h>
#include <stdio.h>
#include <sys/socket.h>
#include <string.h>
#include <unistd.h>
#include <libgen.h>
#include <stdlib.h>
#include <errno.h>
#include <sys/stat.h>
#include <wchar.h>

#include "../user_api/user_api.h"
#include "../conn/conn.h"

typedef struct file_send {
    char * Fdata;
    long int Fsize;
}file_send;

static void clean_buffer(void* arg) {
    free(arg);
    return;
}

static void close_socket(void* arg) {
    int* socket = (int *)arg;
    close(*socket);
    return;
}

file_send* get_file(char* token) {
    char filename_path[FILENAME_MAX * 10];
    sprintf(filename_path, "./files/%s", token);
    FILE* fp = fopen(filename_path, "r");

    if (fp == NULL) {
        printf("the file was deleted mid sending, not cool.");
        return NULL;
    }

    fseek(fp, 0L, SEEK_END);

    long int res = ftell(fp);
    fseek(fp, 0L, SEEK_SET);

    // we want a buffer at most the size of the entire file
    char * buffer = (char *)malloc(sizeof(char) * (res + 1));
    
    if (!buffer) {
        printf("no memory to send the file.");
        return NULL;
    }

    long int bytes_read = 0;
    while (1) {
        int result = fread(buffer+bytes_read, 1, res-bytes_read, fp);

        bytes_read += result;

        if (bytes_read != res) {
            if ( ferror(fp) != 0) {
                printf("the errno is: %s", strerror(errno));
                clearerr(fp);
                continue;
            }
            continue;
        }
        break;
    }
    
    fclose(fp);    
    buffer[res] = '\n';
    file_send* file = malloc(sizeof(file_send));
    file->Fsize = res;
    file->Fdata = buffer;
    return file;
}

int invalid_file(char* token) {
  if (invalid_filename(token)) {
      return 1;
  }
  
  char path[FILENAME_MAX *10];  
  sprintf(path, "./files/%s", token);
      
  struct stat file_info;

  if (stat(path, &file_info) != 0) {
      return 1;
  }
  
  char check_path[FILENAME_MAX * 2];
  
  sprintf(check_path, "./files");
  int result = strcmp(dirname(path), check_path);
  if (result) {
      printf("broooo stop hacking me broooo");
      return 2;
  }

  if (access(path,F_OK) != 0) {
      return 3;
  }

  return 0;
}

void *server(void *urip) {
  struct sockaddr_in *server_urip = {};
  server_urip = (struct sockaddr_in *)urip;
  int server_sock = bind_server_tcp(*server_urip);
  pthread_cleanup_push(close_socket, &server_sock);
  while (1) {
      // establish connection to client/peer to peer tcp, we are the server.
      struct sockaddr_in clientaddr;
      socklen_t  addrlen = sizeof(clientaddr);
      int client_sock = accept(server_sock,(struct sockaddr *)&clientaddr, &addrlen);

      if (client_sock <  0) {
          continue;
      }
      pthread_cleanup_push(close_socket, &client_sock);
      char* buffer = NULL;
         
      receive_message_tcp_server(client_sock, &buffer, 0);

      if (buffer == NULL) {
        fflush(NULL);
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
      
      // we hold all our files in path inside files, notably, this is relevant for
      // protecting our server files
      
      int result = invalid_file(token);

      if (result== 1) {
          sprintf(msg, "ERR");
          send_message_tcp(clientaddr,client_sock,msg,0);
      }

      else if (result==2) {
          char str[INET_ADDRSTRLEN];
          sprintf(msg, "ERR");
          printf("WARNING: logged the following attack: \n Buffer: %s\n IP address: %s", buffer, inet_ntop(AF_INET,&clientaddr.sin_addr,str,INET_ADDRSTRLEN ));
          send_message_tcp_server(clientaddr, client_sock, msg, 0);
      }

      else if (result == 3) {
          sprintf(msg, "RGT NOK");
          send_message_tcp_server(clientaddr, client_sock, msg, 0);
      }
      
      else {
          file_send* file_to_send = get_file(token);
          sprintf(msg, "RGT OK %ld ", file_to_send->Fsize);    

          pthread_cleanup_push(clean_buffer, file_to_send);
          pthread_cleanup_push(clean_buffer, file_to_send->Fdata);          

          send_message_tcp_server(clientaddr, client_sock, msg, 0);
          send_message_tcp_server(clientaddr, client_sock, file_to_send->Fdata, 0);

          pthread_cleanup_pop(1);
          pthread_cleanup_pop(1);
          
      }
      pthread_cleanup_pop(1);
  }
  pthread_cleanup_pop(1);
}
