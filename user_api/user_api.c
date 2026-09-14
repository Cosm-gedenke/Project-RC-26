#include "user_api.h"
#include<unistd.h>
#include <arpa/inet.h>
#include <ctype.h>
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>

const int MESSAGE_SIZE = 30;
const char ERROR_CODE[] = "ERR";
/** compares whether a message is an error or not
returns the value corresponding to the number of letters different between the
code and ERR*/
int is_error(char* code) { return strcmp(code, ERROR_CODE); }

/** checks whether the password is valid and returns different values depending
on whether the password is valid or not

password- char pointer with password

returns 1 in case it is not valid, 0 otherwise */
int check_password(char* password) {
    if (strlen(password) != PASSWORD_LEN) {
        return 1;
    }
    for (char* i = password; i != password + PASSWORD_LEN; i++)
        if (!isalnum(*i)) return 1;
    return 0;
}
/** verifies whether uuid is valid, returns different values depending on
whether the uuid is valid or not

uuid- char pointer with user id

returns 1 in case it is not valid, 0 otherwise */
int check_uuid(char* uuid) {
    // FIXME implement char by char numeric verification, I had no patience
    if (strlen(uuid) != UUID_LEN) return 1;
    for (char* i = uuid; i != uuid + UUID_LEN; i++)
        if (!isdigit(*i)) return 1;
    return 0;
}

/** sends an udp message to the Directory server

dsip - Directory server sockaddr_in struct

udp_sock - the descriptor for the udp_sock binded to the process

msg - the message to be sent over char pointer

debug - debug int value

returns -1 in case it fails, 0 otherwise */
int send_message_udp(struct sockaddr_in dsip, int udp_sock, char* msg,
                     int debug) {
    if (debug == 1) {
        char debug_dsip_addr[INET_ADDRSTRLEN];
        inet_ntop(AF_INET, &(dsip.sin_addr), debug_dsip_addr, INET_ADDRSTRLEN);

        printf(" current Directory server info:\n");
        printf("DEBUG, DS server ip: %s\n", debug_dsip_addr);
        printf("DEBUG, DS server socket: %d\n", ntohs(dsip.sin_port));
        printf(" now sending message, '%s' to the udp server...\n", msg);
    }

    int result = sendto(udp_sock, msg, MESSAGE_SIZE, 0,
                        (const struct sockaddr*)&dsip, sizeof(dsip));
    if (result == -1) {
        if (debug == 1) {
            printf("error: %d\n", errno);
        }
        printf("message failed to send, please try again later\n");
        return -1;
    }

    if (result != MESSAGE_SIZE) {
        if (debug == 1) {
            printf(
                "the message sent via UDP failed to be sent with the full "
                "message length, we need to handle this properly\n");
        }
    }

    if (debug == 1) {
        printf("the message was sent via udp\n");
    }

    return 0;
}

/** receive a message from the Directory Server server

dsip - struct sockaddr_in correspoding to the information of the directory
server

udp_sock - int descriptor of the socket binded to this process

msg - char pointer corresponding to the buffer to load the message into

debug - int debug for debugging
*/
int receive_msg_udp(struct sockaddr_in dsip, int udp_sock, char* msg,
                    int debug) {
    int i = 0;
    int size;
    socklen_t slen = sizeof(dsip);
    
    while (i < 4) {
        i++;
        size = recvfrom(udp_sock, msg, 1024, 0,
                            (struct sockaddr*)&dsip, &slen);
        if (size == -1) {
            if (debug == 1){
                printf("error receiving message\n trying again: %d", errno);
            }
            //maybe make sleep less, probably not efficient, however it might not be required
            sleep(1);
            continue;
        }
        
        // null terminate the received info
        msg[size] = '\0';

        if (debug == 1) {
            printf("received the following message from the server:\n %s", msg);
        }
        return 0;
    }
    printf("wasn't able to receive message, server might be down\n");
    return 1;
}

// FIXME change login function to store info about user
/** logs in into the directory server

dsip - struct sockaddr_in correspoding to the information of the directory
server

urip - struct sockaddr_in correspoding to the information of the user server

input - char pointer input to be sent

udp-sock - int descriptor for sock binded to this process

uuid - char pointer for user id

password - char pointer for password

debug - int for debugging
*/
int login(struct sockaddr_in dsip, struct sockaddr_in urip, char* input,
          int debug, int udp_sock, char* uuid, char* password) {
    char uuid_temp[UUID_LEN + 1];
    char password_temp[PASSWORD_LEN + 1];
    char message[MESSAGE_SIZE + 1];
    message[0] = uuid_temp[0] = password_temp[0] = '\0';
    strcat(message, "LIN ");

    if (input == NULL) {
        printf(
            "login function is as follows:\n login UUID password, your input "
            "lacked that");
        return -1;
    }
    strcpy(uuid_temp, input);

    if (debug == 1) {
        printf(
            " now entered into logging in function, this is your respective "
            "UID input:\n {%s}\n",
            input);
    }

    if (check_uuid(input)) {
        printf(
            " your UUID is not a six digit one, or not numeric please "
            "understand that's an invalid user!\n");
        return -1;
    }
    strcat(message, input);
    strcat(message, " ");

    input = strtok(NULL, " ");

    if (input == NULL) {
        printf(
            "login function is as follows:\n login UUID password, your input "
            "lacked that");
        return -1;
    }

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
    // password temporary not actually storing anything
    strcpy(password_temp, input);
    strcat(message, input);

    char port[10];
    sprintf(port, " %d", ntohs(urip.sin_port));
    strcat(message, port);
    if (debug == 1) {
        printf(" the message being sent is:\n %s", message);
        printf("\n\n %s %s\n\n", uuid_temp, password_temp);
    }

    if (send_message_udp(dsip, udp_sock, message, debug)) return 1;

    char reply_buffer[MESSAGE_SIZE];
    if (receive_msg_udp(dsip, udp_sock, reply_buffer, debug)) {
        printf("could not receive message");
        return 1;
    }
    fflush(NULL);
    char* reply = strtok(reply_buffer, " ");

    if (!strcmp(reply, "ERR")) {
        printf("unexpected protocol message sent\n");
        return 1;
    }
    // FIXME change this, inconsistent nesting in functions is confusing
    if (!strcmp(reply, "RLI")) {
        reply = strtok(NULL, " ");

        if (!strncmp(reply, "OK", 2)) {
            printf("\nuser %s logged in succesfully\n", uuid);
            memcpy(uuid, uuid_temp, UUID_LEN + 1);
            memcpy(password, password_temp, PASSWORD_LEN + 1);
            return 0;
        }
        if (!strncmp(reply, "NOK", 3)) {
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
// TODO make sure it works, in theory it doesn't currently due to login not
// storing passwords
/** unregisters user from the directory server

dsip - struct sockaddr_in correspoding to the information of the directory
server

udp-sock - int descriptor for sock binded to this process

uuid - char pointer for user id

password - char pointer for password

debug - int for debugging
*/

int unregister(struct sockaddr_in dsip, int udp_sock, char* uuid,
               char* password, int debug) {
    char msg[MESSAGE_SIZE];
    sprintf(msg, "UNR %s %s", uuid, password);
    if (send_message_udp(dsip, udp_sock, msg, debug)) return 1;

    if (receive_msg_udp(dsip, udp_sock, msg, debug)) return 1;

    char* reply = strtok(msg, " ");

    if (is_error(reply)) return 1;

    if (strncmp(reply, "RUR", 3)) {
        printf("incorrect protocol received\n");
        return 1;
    }
    reply = strtok(NULL, " ");

    if (reply == NULL) {
        printf("no status given\n");
        return 1;
    }
    if (strncmp(reply, "OK", 2)) {
        printf("user unregistered succefully\n");
        return 0;
    } else if (strncmp(reply, "NOK", 3)) {
        printf("user not logged in\n");
        return 1;
    } else if (strncmp(reply, "UNR", 3)) {
        printf("user not registered\n");
        return 1;
    } else if (strncmp(reply, "WRP", 3)) {
        // nao percebo como eh que isto acontece se eh o nosso programa a
        // guardar a password
        printf("wrong password\n");
        return 1;
    }
    printf("invalid status\n");
    return 1;
}

// just works, once again if login is functional

/** logs out of the directory server

dsip - struct sockaddr_in correspoding to the information of the directory
server

udp-sock - int descriptor for sock binded to this process

uuid - char pointer for user id

password - char pointer for password

debug - int for debugging
*/
int logout(struct sockaddr_in dsip, int udp_sock, char* uuid, char* password,
           int debug) {
    char msg[MESSAGE_SIZE];
    sprintf(msg, "LOU %s %s", uuid, password);
    if (send_message_udp(dsip, udp_sock, msg, debug)) return 1;

    if (receive_msg_udp(dsip, udp_sock, msg, debug)) return 1;

    char* reply = strtok(msg, " ");

    if (is_error(reply)) return 1;

    if (strncmp(reply, "RLO", 3)) {
        printf("incorrect protocol received\n");
        return 1;
    }
    reply = strtok(NULL, " ");

    if (reply == NULL) {
        printf("no status given\n");
        return 1;
    }
    if (strncmp(reply, "OK", 2)) {
        printf("user logged out succefully\n");
        return 0;
    } else if (strncmp(reply, "NLG", 3)) {
        printf("user not logged in\n");
        return 1;
    } else if (strncmp(reply, "UNR", 3)) {
        printf("user not registered\n");
        return 1;
    } else if (strncmp(reply, "WRP", 3)) {
        // nao percebo como eh que isto acontece se eh o nosso programa a
        // guardar a password
        printf("wrong password\n");
        return 1;
    }
    printf("invalid status\n");
    return 1;
}

// FIXME this might have to clean up dynamic memory, if it is a requisite
/** exits application
debug - int for debugging
*/
int exit_app(int debug) { exit(0); }
