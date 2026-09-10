#include "user_api.h"

#include <arpa/inet.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

const int MESSAGE_SIZE = 30;
const char ERROR_CODE[] = "ERR";

int is_error(char* code) { return strcmp(code, ERROR_CODE); }

int check_password(char* password) {
    if (strlen(password) != 8) {
        return 1;
    }
    // FIXME check alfanuemric

    return 0;
}

int send_message_udp(struct sockaddr_in dsip, int udp_sock, char* msg) {
    // sendto
    return 0;
}
int receive_msg_udp(struct sockaddr_in dsip, int udp_sock, char* msg) {
    // receive msg
}
// FIXME to implement
int login(struct sockaddr_in dsip, char* input, int debug, int udp_sock) {
    if (debug == 1) {
        printf(
            " now entered into logging in function, this is your respective "
            "UID input:\n {%s}",
            input);
    }
    // FIXME maybe wrong bcs input is reused
    input = strtok(input, " ");
    // FIXME implement char by char numeric verification, I had no patience
    // maybe we have to store the value for print message
    if (strlen(input) != 6) {
        printf(
            " your UUID is not a six digit one, or not numeric please "
            "understand that's an invalid user!\n");
        return -1;
    }

    char* str1 = (char*)malloc(MESSAGE_SIZE);
    // FIXME str1 has to start with LOU
    strcat(str1, input);
    input = strtok(NULL, " ");

    if (debug == 1) {
        printf(
            " now entered into logging in function, this is your respective "
            "password input:\n {%s}",
            input);
    }
    // FIXME same here, but alphanumeric
    if (check_password(input)) {
        printf(
            " your password is not a eight digit one, or not alphanumeric "
            "please understand that's an invalid user!\n");
        return -1;
    }
    char port[10];
    sprintf(port, "%d\n", dsip.sin_port);
    strcat(str1, port);

    if (send_message_udp(dsip, udp_sock, str1)) {
        printf("failed to send");
        return 1;
    }
    free(str1);

    char reply_buffer[MESSAGE_SIZE];
    if (receive_msg_udp(dsip, udp_sock, reply_buffer)) {
        printf("could not send message");
        return 1;
    }
    char* reply = strtok(reply_buffer, " ");

    if (!strcmp(reply, "ERR")) {
        printf("unexpected protocol message sent\n");
        return 1;
    }
    if (!strcmp(reply, "RLI") && (reply = strtok(NULL, " ")) != NULL) {
        if (!strcmp(reply, "OK")) {
            printf("user logged in succesfully\n");
            return 0;
        }
        if (!strcmp(reply, "NOK")) {
            printf("incorrect password\n");
            return 1;
        }
        if (!strcmp(reply, "REG")) {
            printf("user registered\n");
            return 0;
        }
    }
    printf("unexpected protocol message received");
    return 1;
}
// FIXME to implement
int publish(struct sockaddr_in dsip, char* file, int debug) { return 0; }
// FIXME to implement
int remove_file(struct sockaddr_in dsip, char* file, int debug) { return 0; }
// FIXME to implement
int list(struct sockaddr_in dsip, char* input, int debug) { return 0; }
// FIXME to implement
int versions(struct sockaddr_in dsip, int debug) { return 0; }
// FIXME to implement
int where(struct sockaddr_in dsip, char* input, int debug) { return 0; }
// FIXME to implement
int get(struct sockaddr_in dsip, char* input, int debug) { return 0; }
// FIXME to implement
int unregister(struct sockaddr_in dsip, int debug) { return 0; }
// FIXME to implement
int logout(struct sockaddr_in dsip, int debug) { return 0; }
// FIXME to implement
int exit_app(int debug) { return 0; }
