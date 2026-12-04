#include <pthread.h>
#include <stdio.h>
#include <sys/socket.h>
#include <sys/time.h>
#include <string.h>
#include <unistd.h>
#include <libgen.h>
#include <stdlib.h>
#include <errno.h>
#include <sys/stat.h>

#include "../user_api/user_api.h"
#include "../conn/conn.h"

// how long we wait for a slow or silent peer before dropping it, so one peer
// cannot block the server (or the exit command) forever
#define PEER_TIMEOUT_SEC 10

typedef struct file_send {
    char * Fdata;
    long int Fsize;
}file_send;

static void close_socket(void* arg) {
    int* socket = (int *)arg;
    close(*socket);
    return;
}

static void free_file(file_send* file) {
    if (file == NULL) return;
    free(file->Fdata);
    free(file);
}

/** reads ./files/token into memory

Fdata holds the Fsize bytes of the file followed by a '\n', so the reply data
and its terminator can be sent in one go (Fsize + 1 bytes). It is binary data,
not a string: never use strlen on it.

returns NULL if the file can't be read completely */
static file_send* get_file(char* token) {
    char filename_path[FILENAME_MAX + 10];
    snprintf(filename_path, sizeof(filename_path), "./files/%s", token);
    FILE* fp = fopen(filename_path, "rb");

    if (fp == NULL) {
        printf("the file was deleted mid sending, not cool.\n");
        return NULL;
    }

    struct stat file_info;
    if (fstat(fileno(fp), &file_info) != 0 || file_info.st_size > MAX_FILE_SIZE) {
        fclose(fp);
        return NULL;
    }
    long int res = (long int)file_info.st_size;

    // the file plus the final '\n'
    char * buffer = (char *)malloc(res + 1);
    if (!buffer) {
        printf("no memory to send the file.\n");
        fclose(fp);
        return NULL;
    }

    long int bytes_read = 0;
    while (bytes_read < res) {
        size_t result = fread(buffer + bytes_read, 1, res - bytes_read, fp);
        if (result == 0) {
            // EOF or a read error: the file changed while we were reading it
            printf("could not read %s: %s\n", token, strerror(errno));
            free(buffer);
            fclose(fp);
            return NULL;
        }
        bytes_read += result;
    }

    fclose(fp);
    buffer[res] = '\n';

    file_send* file = malloc(sizeof(file_send));
    if (!file) {
        free(buffer);
        return NULL;
    }
    file->Fsize = res;
    file->Fdata = buffer;
    return file;
}

/** checks a requested filename

returns 0 if the file can be served, 1 if the name is not a valid filename,
2 if the path escapes ./files (an attack), 3 if we don't have that file */
static int invalid_file(char* token) {
  if (invalid_filename(token)) {
      return 1;
  }

  char path[FILENAME_MAX + 10];
  snprintf(path, sizeof(path), "./files/%s", token);

  // dirname may modify its argument, so it gets its own copy
  char dir_path[FILENAME_MAX + 10];
  snprintf(dir_path, sizeof(dir_path), "%s", path);
  if (strcmp(dirname(dir_path), "./files")) {
      printf("broooo stop hacking me broooo\n");
      return 2;
  }

  struct stat file_info;
  if (stat(path, &file_info) != 0 || !S_ISREG(file_info.st_mode)) {
      return 3;
  }

  return 0;
}

/** handles one peer request ("GET Fname\n") on an accepted connection

replies with "RGT OK Fsize Fdata\n", "RGT NOK\n" or "ERR\n". The caller closes
the socket. */
static void handle_client(int client_sock, struct sockaddr_in* clientaddr) {
  char* buffer = NULL;

  if (receive_message_tcp_server(client_sock, &buffer, 0) != 0 ||
      buffer == NULL) {
      return;
  }

  // keep a copy of the raw request for the attack log, strtok cuts buffer up
  char request[FILENAME_MAX + 10];
  snprintf(request, sizeof(request), "%s", buffer);

  char* save = NULL;
  char* command = strtok_r(buffer, " ", &save);
  char* token = command ? strtok_r(NULL, " ", &save) : NULL;
  char* extra = token ? strtok_r(NULL, " ", &save) : NULL;

  // anything other than exactly "GET Fname" is a protocol error
  if (command == NULL || strcmp(command, "GET") || token == NULL ||
      extra != NULL) {
      send_message_tcp_server(*clientaddr, client_sock, "ERR\n", 0);
      free(buffer);
      return;
  }

  // we hold all our files in path inside files, notably, this is relevant for
  // protecting our server files
  int result = invalid_file(token);

  if (result == 1) {
      send_message_tcp_server(*clientaddr, client_sock, "ERR\n", 0);
  }

  else if (result == 2) {
      char str[INET_ADDRSTRLEN];
      printf("WARNING: logged the following attack: \n Buffer: %s\n IP address: %s\n",
             request, inet_ntop(AF_INET, &clientaddr->sin_addr, str, INET_ADDRSTRLEN));
      send_message_tcp_server(*clientaddr, client_sock, "ERR\n", 0);
  }

  else if (result == 3) {
      send_message_tcp_server(*clientaddr, client_sock, "RGT NOK\n", 0);
  }

  else {
      file_send* file_to_send = get_file(token);
      if (file_to_send == NULL) {
          send_message_tcp_server(*clientaddr, client_sock, "RGT NOK\n", 0);
      } else {
          char msg[64];
          snprintf(msg, sizeof(msg), "RGT OK %ld ", file_to_send->Fsize);

          // the data is binary, so it is sent by length: Fsize bytes + '\n'
          if (send_message_tcp_server(*clientaddr, client_sock, msg, 0) == 0 &&
              send_all(client_sock, file_to_send->Fdata,
                       file_to_send->Fsize + 1) != 0) {
              printf("the peer disconnected while receiving %s\n", token);
          }
          free_file(file_to_send);
      }
  }

  free(buffer);
}

void *server(void *urip) {
  struct sockaddr_in *server_urip = (struct sockaddr_in *)urip;
  int server_sock = bind_server_tcp(*server_urip);

  if (server_sock < 0) {
      printf("the peer server could not start, other users won't be able to "
             "get your files\n");
      return NULL;
  }

  pthread_cleanup_push(close_socket, &server_sock);
  while (1) {
      // establish connection to client/peer to peer tcp, we are the server.
      // accept is where the thread gets cancelled on exit
      struct sockaddr_in clientaddr;
      socklen_t  addrlen = sizeof(clientaddr);
      int client_sock = accept(server_sock,(struct sockaddr *)&clientaddr, &addrlen);

      if (client_sock <  0) {
          if (errno == EINTR || errno == ECONNABORTED) continue;
          // e.g. out of file descriptors: don't spin, wait a bit and retry
          printf("accept failed: %s\n", strerror(errno));
          sleep(1);
          continue;
      }

      // a request is never cut in half by exit: the socket and buffers are
      // always released, and the timeouts bound how long this can take
      int old_state;
      pthread_setcancelstate(PTHREAD_CANCEL_DISABLE, &old_state);

      struct timeval timeout = {.tv_sec = PEER_TIMEOUT_SEC, .tv_usec = 0};
      setsockopt(client_sock, SOL_SOCKET, SO_RCVTIMEO, &timeout, sizeof(timeout));
      setsockopt(client_sock, SOL_SOCKET, SO_SNDTIMEO, &timeout, sizeof(timeout));

      handle_client(client_sock, &clientaddr);
      close(client_sock);

      pthread_setcancelstate(old_state, NULL);
  }
  pthread_cleanup_pop(1);
  return NULL;
}
