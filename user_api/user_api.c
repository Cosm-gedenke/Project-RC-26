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
int check_uuid(char* uuid) {
    // FIXME implement char by char numeric verification, I had no patience
    if (strlen(uuid) != 6) return 1;
    return 0;
}

int send_message_udp(struct sockaddr_in dsip, int udp_sock, char* msg) {
    // sendto
    printf("failed to send");
    return 0;
}
int receive_msg_udp(struct sockaddr_in dsip, int udp_sock, char* msg) {
    // receive msg
    return 0;
}
// FIXME to implement
int login(struct sockaddr_in dsip, char* input, int debug, int udp_sock,
          char* uuid, char* password) {
    char uuid_temp[UUID_LEN + 1];
    char password_temp[PASSWORD_LEN + 1];

    if (debug == 1) {
        printf(
            " now entered into logging in function, this is your respective "
            "UID input:\n {%s}",
            input);
    }
    input = strtok(NULL, " ");
    // maybe we have to store the value for print message
    if (check_uuid(input)) {
        printf(
            " your UUID is not a six digit one, or not numeric please "
            "understand that's an invalid user!\n");
        return -1;
    }
    strcpy(uuid_temp, input);

    // FIXME why allocated dinamically
    char str1[MESSAGE_SIZE];
    str1[0] = '\0';
    strcat(str1, "LIN ");
    strcat(str1, input);

    input = strtok(NULL, " ");
    if (debug == 1) {
        printf(
            " now entered into logging in function, this is your respective "
            "password input:\n {%s}",
            input);
    }
    if (check_password(input)) {
        printf(
            " your password is not a eight digit one, or not alphanumeric "
            "please understand that's an invalid user!\n");
        return -1;
    }
    strcpy(password_temp, input);
    strcat(str1, input);

    char port[10];
    sprintf(port, " %d\n", dsip.sin_port);
    strcat(str1, port);

    if (send_message_udp(dsip, udp_sock, str1)) return 1;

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
            strcpy(uuid, uuid_temp);
            strcpy(password, password_temp);
            return 0;
        }
        if (!strcmp(reply, "NOK")) {
            printf("incorrect password\n");
            return 1;
        }
        if (!strcmp(reply, "REG")) {
            strcpy(uuid, uuid_temp);
            strcpy(password, password_temp);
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
int unregister(struct sockaddr_in dsip, int udp_sock, char* uuid,
               char* password, int debug) {
    char msg[MESSAGE_SIZE];
    sprintf(msg, "UNR %s %s\n", uuid, password);
    if (send_message_udp(dsip, udp_sock, msg)) return 1;

    if (receive_msg_udp(dsip, udp_sock, msg)) return 1;

    char* reply = strtok(msg, " ");

    if (is_error(reply)) return 1;

    if (strcmp(reply, "RUR")) {
        printf("incorrect protocol received\n");
        return 1;
    }
    reply = strtok(NULL, " ");

    if (reply == NULL) {
        printf("no status given\n");
        return 1;
    }
    if (strcmp(reply, "OK")) {
        printf("user unregistered succefully\n");
        return 0;
    } else if (strcmp(reply, "NOK")) {
        printf("user not logged in\n");
        return 1;
    } else if (strcmp(reply, "UNR")) {
        printf("user not registered\n");
        return 1;
    } else if (strcmp(reply, "WRP")) {
        // nao percebo como eh que isto acontece se eh o nosso programa a
        // guardar a password
        printf("wrong password\n");
        return 1;
    }
    printf("invalid status\n");
    return 1;
}

int logout(struct sockaddr_in dsip, int udp_sock, char* uuid, char* password,
           int debug) {
    char msg[MESSAGE_SIZE];
    sprintf(msg, "LOU %s %s\n", uuid, password);
    if (send_message_udp(dsip, udp_sock, msg)) return 1;

    if (receive_msg_udp(dsip, udp_sock, msg)) return 1;

    char* reply = strtok(msg, " ");

    if (is_error(reply)) return 1;

    if (strcmp(reply, "RLO")) {
        printf("incorrect protocol received\n");
        return 1;
    }
    reply = strtok(NULL, " ");

    if (reply == NULL) {
        printf("no status given\n");
        return 1;
    }
    if (strcmp(reply, "OK")) {
        printf("user logged out succefully\n");
        return 0;
    } else if (strcmp(reply, "NLG")) {
        printf("user not logged in\n");
        return 1;
    } else if (strcmp(reply, "UNR")) {
        printf("user not registered\n");
        return 1;
    } else if (strcmp(reply, "WRP")) {
        // nao percebo como eh que isto acontece se eh o nosso programa a
        // guardar a password
        printf("wrong password\n");
        return 1;
    }
    printf("invalid status\n");
    return 1;
}
// FIXME to implement
int exit_app(int debug) { return 0; }
