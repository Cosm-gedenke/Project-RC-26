#include "user_api.h"

#include <arpa/inet.h>
#include <ctype.h>
#include <netinet/in.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <sys/stat.h>
#include <unistd.h>

#include "../conn/conn.h"

#define WRP "wrong password\n"
#define NLG "not logged in\n"
#define UNR "not registered\n"

const char ERROR_CODE[] = "ERR";

int is_error(char* code) {
    if (code == NULL) {
        printf("empty reply from the DS\n");
        return 1;
    }
    if (!strcmp(code, ERROR_CODE)) {
        printf("the DS rejected the request (ERR)\n");
        return 1;
    }
    return 0;
}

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
    if (strlen(uuid) != UUID_LEN) return 1;
    for (char* i = uuid; i != uuid + UUID_LEN; i++)
        if (!isdigit(*i)) return 1;
    return 0;
}
/** logs into the directory server

dsip - struct sockaddr_in corresponding to the information of the directory
server

urip - struct sockaddr_in corresponding to the information of the user server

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
    uuid_temp[0] = password_temp[0] = '\0';

    if (input == NULL) {
        printf(
            "login function is as follows:\n login UUID password, your input "
            "lacked that\n");
        return -1;
    }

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
    strcpy(uuid_temp, input);

    input = strtok(NULL, " ");

    if (input == NULL) {
        printf(
            "login function is as follows:\n login UUID password, your input "
            "lacked that\n");
        return 1;
    }

    if (debug == 1) {
        printf(
            " now entered into logging in function, this is your respective "
            "password input:\n {%s}\n",
            input);
    }
    if (check_password(input)) {
        printf(
            " your password is not an eight character one, or not alphanumeric "
            "please understand that's an invalid user!\n");
        return 1;
    }
    strcpy(password_temp, input);

    sprintf(message, "LIN %s %s %d\n", uuid_temp, password_temp,
            ntohs(urip.sin_port));

    if (debug == 1) {
        printf(" the message being sent is:\n %s", message);
        printf("\n\n %s %s\n\n", uuid_temp, password_temp);
    }

    if (send_message_udp(dsip, udp_sock, message, debug)) return 1;

    char reply_buffer[MESSAGE_SIZE];
    if (receive_msg_udp(dsip, udp_sock, reply_buffer, sizeof(reply_buffer),
                        debug)) {
        printf("could not receive message\n");
        return 1;
    }
    char* reply = strtok(reply_buffer, " ");

    if (!strcmp(reply, "ERR")) {
        printf("unexpected protocol message sent\n");
        return 1;
    }
    if (strcmp(reply, "RLI")) {
        printf("unexpected protocol message received\n");
        return 1;
    }

    reply = strtok(NULL, " ");

    if (!strncmp(reply, "OK", 2)) {
        memcpy(uuid, uuid_temp, UUID_LEN + 1);
        memcpy(password, password_temp, PASSWORD_LEN + 1);
        printf("\nuser %s logged in successfully\n", uuid);
        return 0;
    }
    if (!strncmp(reply, "NOK", 3)) {
        printf("incorrect password\n");
        return 1;
    }
    if (!strncmp(reply, "REG", 3)) {
        strcpy(uuid, uuid_temp);
        strcpy(password, password_temp);
        printf("user %s registered\n", uuid);
        return 0;
    }

    printf("unexpected protocol message received\n");
    return 1;
}

int invalid_filename(char* file) {
    int i;
    for (i = 0; i < MAX_FILENAME; i++) {
        char ch = *(file + i);
        if (isalnum(ch) || ch == '_' || ch == '-') continue;
        if (ch == '.') {
            break;
        }
        return 1;  // '\0' before the dot, '/', or any other character
    }
    if (*(file + i) != '.') return 1;
    if (i == 0) return 1;
    i++;
    for (int j = i; j < 3 + i; j++) {
        if (!isalnum(*(file + j))) return 1;
    }
    // nothing may follow the 3-letter extension, and max 24 chars in total
    if (*(file + i + 3) != '\0' || i + 3 > MAX_FILENAME) return 1;
    return 0;
}

int invalid_label(char* label) {
    int s = 0;
    while (*label != '\0') {
        char ch = *label;
        if (s++ < 20 && (isalnum(ch) || ch == '-' || ch == '_')) {
            label++;
        } else
            return 1;
    }
    return 0;
}
int publish(struct sockaddr_in dsip, int udp_sock, char* input, char* uuid,
            char* password, int debug) {
    char filename[FILENAME_MAX];
    filename[0] = '\0';

    if (input == NULL) {
        printf(
            "publish function is as follows:\n publish filename label, your "
            "input lacked that\n");
        return -1;
    }

    if (debug == 1) {
        printf(
            " now entered into publishing function, this is your respective "
            "filename input:\n {%s}\n",
            input);
    }

    if (invalid_filename(input)) {
        printf("Invalid filename\n");
        return 1;
    }

    char path[FILENAME_MAX + 10];

    // we hold all our files in path inside files, notably, this is relevant for
    // protecting our server files
    sprintf(path, "./files/%s", input);

    if (access(path, F_OK)) {
        printf(
            " file not found in the local directory (should be in directory "
            "named \"files\")\n");
        return 1;
    }

    struct stat file_info;
    strcpy(filename, input);

    if (stat(path, &file_info) != 0) {
        printf("Error getting file size.\n");
        return 1;
    }
    if (file_info.st_size > MAX_FILE_SIZE) {
        printf("file %s is too big, the limit is %d bytes\n", input,
               MAX_FILE_SIZE);
        return 1;
    }

    input = strtok(NULL, " ");

    if (input == NULL) {
        printf(
            "publish function is as follows:\n publish filename label, "
            "your input lacked that\n");
        return 1;
    }

    if (invalid_label(input)) {
        printf("Invalid label\n");
        return 1;
    }

    char msg[MESSAGE_SIZE];

    sprintf(msg, "PUB %s %s %s %lld %s\n", uuid, password, filename,
            file_info.st_size, input);

    if (debug) printf("%s", msg);

    if (send_message_udp(dsip, udp_sock, msg, debug)) return 1;
    if (receive_msg_udp(dsip, udp_sock, msg, sizeof(msg), debug)) return 1;

    char* reply = strtok(msg, " ");
    if (strncmp(reply, "RPB", 3)) {
        printf("incorrect protocol received\n");
        return 1;
    }
    reply = strtok(NULL, " ");
    if (is_error(reply)) {
        return 1;
    }

    if (reply == NULL) {
        printf("no status given\n");
        return 1;
    }
    if (!strncmp(reply, "OK", 2)) {
        printf("file %s published successfully\n", filename);
        return 0;
    } else if (!strncmp(reply, "NOK", 3)) {
        printf("file %s could not be published\n", filename);
        return 1;
    } else if (!strncmp(reply, "UNR", 3)) {
        printf(UNR);
        return 1;
    } else if (!strncmp(reply, "WRP", 3)) {
        printf(WRP);
        return 1;
    } else if (!strncmp(reply, "NLG", 3)) {
        printf(NLG);
        return 1;
    }
    printf("invalid status\n");
    return 1;
}

int remove_file(struct sockaddr_in dsip, int udp_sock, char* input, char* uuid,
                char* password, int debug) {
    if (input == NULL) {
        printf(
            "remove function is as follows:\n remove filename, your "
            "input lacked that\n");
        return 1;
    }

    if (debug == 1) {
        printf(
            " now entered into removing function, this is your respective "
            "filename input:\n {%s}\n",
            input);
    }

    if (invalid_filename(input)) {
        printf("Invalid filename\n");
        return 1;
    }

    char msg[MESSAGE_SIZE];
    sprintf(msg, "REM %s %s %s\n", uuid, password, input);
    if (send_message_udp(dsip, udp_sock, msg, debug)) return 1;
    if (receive_msg_udp(dsip, udp_sock, msg, sizeof(msg), debug)) return 1;

    char* reply = strtok(msg, " ");
    // FIXME mensagens de erro tem de ser as do enunciado
    if (strncmp(reply, "RRM", 3)) {
        printf("incorrect protocol received\n");
        return 1;
    }
    reply = strtok(NULL, " ");
    if (is_error(reply)) return 1;

    if (reply == NULL) {
        printf("no status given\n");
        return 1;
    }
    if (!strncmp(reply, "OK", 2)) {
        printf("file %s removed successfully\n", input);
        return 0;
    } else if (!strncmp(reply, "NOK", 3)) {
        printf("file %s was not published\n", input);
        return 1;
    } else if (!strncmp(reply, "UNR", 3)) {
        printf(UNR);
        return 1;
    } else if (!strncmp(reply, "WRP", 3)) {
        printf(WRP);
        return 1;
    } else if (!strncmp(reply, "NLG", 3)) {
        printf(NLG);
        return 1;
    }
    printf("invalid status\n");
    return 1;
}

int list(struct sockaddr_in dsip, int udp_sock, int debug) {
    char msg[(FILENAME_MAX + 1) * 50 + 4];
    if (send_message_udp(dsip, udp_sock, "LST\n", debug)) return 1;
    if (receive_msg_udp(dsip, udp_sock, msg, sizeof(msg), debug)) return 1;

    char* reply = strtok(msg, " ");
    // FIXME mensagens de erro tem de ser as do enunciado
    if (strncmp(reply, "RLS", 3)) {
        printf("incorrect protocol received\n");
        return 1;
    }
    reply = strtok(NULL, " ");
    if (is_error(reply)) return 1;

    if (reply == NULL) {
        printf("no status given\n");
        return 1;
    }
    if (strncmp(reply, "OK", 2)) {
        if (!strncmp(reply, "NOK", 3)) {
            printf("no files were published\n");
            return 0;
        } else {
            printf("invalid status\n");
            return 1;
        }
    }
    printf("here are the published files\n");
    char* file = strtok(NULL, " \n");
    do {
        printf("%s\n", file);
        file = strtok(NULL, " \n");
    } while (file != NULL);
    printf("these are all of the published files\n");
    return 0;
}
/** checks that a string is made only of digits and is not empty

returns 1 if it is a valid number, 0 otherwise */
static int is_number(const char* s) {
    if (*s == '\0') return 0;
    for (; *s != '\0'; s++)
        if (!isdigit((unsigned char)*s)) return 0;
    return 1;
}

/** asks the DS (over TCP) for the versions of filename and parses the reply
into the out array

The reply is "RVR status [UID Fsize label publication_time availability]*".
The received text is parsed and freed here, so the caller only deals with the
array, which it owns (usually on the stack).

dsip - Directory Server address
urip - user address (only used by open_port_tcp for error messages)
filename - the resource to ask about
out - array to store the versions in
max - size of out; extra entries sent by the DS are ignored
debug - int for debugging

returns the number of versions stored (0 if the DS replied NOK),
or -1 on any error (already reported to the user) */
static int fetch_versions(struct sockaddr_in dsip, struct sockaddr_in urip,
                          char* filename, version* out, int max, int debug) {
    char msg[MESSAGE_SIZE];
    snprintf(msg, sizeof(msg), "VRS %s\n", filename);

    int tcp_sock = open_port_tcp(urip, debug);
    if (tcp_sock == -1) return -1;

    char* buffer = NULL;
    if (connect_and_send_message_tcp(dsip, tcp_sock, msg, debug) ||
        receive_message_tcp(tcp_sock, &buffer, debug)) {
        close(tcp_sock);
        return -1;
    }
    close(tcp_sock);
    if (debug) printf("message received is %s\n", buffer);

    // own strtok_r state: nothing outside this function depends on it
    char* save = NULL;
    char* code = strtok_r(buffer, " ", &save);

    if (is_error(code)) {
        free(buffer);
        return -1;
    }
    char* status = strtok_r(NULL, " ", &save);

    if (strcmp(code, "RVR") || status == NULL) {
        printf("unexpected reply from the DS\n");
        free(buffer);
        return -1;
    }
    if (!strcmp(status, "NOK")) {
        free(buffer);
        return 0;
    }

    if (strcmp(status, "OK")) {
        printf("unexpected status from the DS: %s\n", status);
        free(buffer);
        return -1;
    }

    int n = 0;
    char* uid;
    while ((uid = strtok_r(NULL, " ", &save)) != NULL) {
        char* fsize = strtok_r(NULL, " ", &save);
        char* label = strtok_r(NULL, " ", &save);
        char* time = strtok_r(NULL, " ", &save);
        char* avail = strtok_r(NULL, " ", &save);

        // every entry must have all 5 fields, each in the expected format
        if (avail == NULL || check_uuid(uid) || !is_number(fsize) ||
            strlen(fsize) > 8 || atol(fsize) > MAX_FILE_SIZE ||
            strlen(label) > MAX_LABEL || strlen(time) != TIME_LEN ||
            (strcmp(avail, "AVL") && strcmp(avail, "NAV"))) {
            printf("malformed version entry in the DS reply\n");
            free(buffer);
            return -1;
        }

        if (n == max) {
            if (debug)
                printf("more than %d versions, ignoring the rest\n", max);
            break;
        }
        version* v = &out[n++];
        snprintf(v->uid, sizeof(v->uid), "%s", uid);
        v->fsize = atol(fsize);
        snprintf(v->label, sizeof(v->label), "%s", label);
        snprintf(v->time, sizeof(v->time), "%s", time);
        v->available = !strcmp(avail, "AVL");
    }

    free(buffer);
    return n;
}

/** versions command: lists every user publishing filename, with the size,
label, publication time and availability of their version */
int versions(struct sockaddr_in dsip, struct sockaddr_in urip, char* filename,
             int debug) {
    if (filename == NULL) {
        printf("usage: versions filename\n");
        return 1;
    }
    if (invalid_filename(filename)) {
        printf("Invalid filename\n");
        return 1;
    }

    version list[MAX_VERSIONS];
    int n = fetch_versions(dsip, urip, filename, list, MAX_VERSIONS, debug);
    if (n < 0) return 1;
    if (n == 0) {
        printf("no versions of %s are published\n", filename);
        return 0;
    }

    printf("versions of %s:\n", filename);
    printf("  %-6s  %10s  %-20s  %-19s  %s\n", "UID", "size (B)", "label",
           "published", "status");
    for (int i = 0; i < n; i++) {
        // publication_time is YYYYMMDD-HHMMSS, shown as YYYY-MM-DD HH:MM:SS
        const char* t = list[i].time;
        printf("  %-6s  %10ld  %-20s  %.4s-%.2s-%.2s %.2s:%.2s:%.2s  %s\n",
               list[i].uid, list[i].fsize, list[i].label, t, t + 4, t + 6,
               t + 9, t + 11, t + 13,
               list[i].available ? "available" : "not available");
    }
    return 0;
}

int where(struct sockaddr_in dsip, int udp_sock, char* filename, char* peeruid,
          struct sockaddr_in* peerip, int debug) {
    char message[FILENAME_MAX + 30];
    sprintf(message, "WHR %s %s\n", filename, peeruid);
    if (debug) {
        printf("the message being sent is: %s", message);
    }
    char reply_buffer[MESSAGE_SIZE];

    if (send_message_udp(dsip, udp_sock, message, debug) ||
        receive_msg_udp(dsip, udp_sock, reply_buffer, sizeof(reply_buffer),
                        debug)) {
        return 1;
    }
    // store here a filename and its respective peer port and ip.
    if (debug) printf("%s", reply_buffer);
    char* token = strtok(reply_buffer, " ");
    if (is_error(token)) return 1;

    if (strncmp(token, "RWH", 3)) {
        printf("the server sent an invalid message\n");
        return 1;
    }

    token = strtok(NULL, " ");

    if (!strncmp(token, "NOK", 2)) {
        printf("user %s is no longer available for %s\n", peeruid, filename);
        return 1;
    }
    if (strncmp(token, "OK", 2)) {
        printf("Invalid status received.\n");
        return 1;
    }

    token = strtok(NULL, " ");

    if (!token) {
        printf("the message lacks IP\n");
        return 1;
    }
    int result = inet_pton(AF_INET, token, &(peerip->sin_addr));
    if (result != 1) {
        printf("invalid peer IP address in reply\n");
        return 1;
    }

    token = strtok(NULL, " \n");
    int port = parse_port(token);
    if (port == 0) {
        printf("invalid peer port in reply\n");
        return 1;
    }
    peerip->sin_family = AF_INET;
    peerip->sin_port = htons(port);
    return 0;
}

int get(struct sockaddr_in dsip, int udp_sock, struct sockaddr_in urip,
        char* filename, int debug) {
    if (filename == NULL) {
        printf("usage: get filename\n");
        return 1;
    }
    // the filename becomes a local path, so it must be strictly valid
    if (invalid_filename(filename)) {
        printf("Invalid filename\n");
        return 1;
    }

    version list[MAX_VERSIONS];
    // if debug is set we are ignoring this outright, debug is a functionality
    // breaking feature MEANT only for debugging!
    int n = 0;
    if (debug == 0) {
        n = fetch_versions(dsip, urip, filename, list, MAX_VERSIONS, debug);
        if (n < 0) return 1;
    }

    // try the available peers in order; WHR rechecks that the peer is still
    // online, so if it went away since the VRS we move on to the next one
    struct sockaddr_in peerip;
    int found = 0;
    if (debug == 0) {
        for (int i = 0; i < n && !found; i++) {
            if (!list[i].available) continue;
            if (debug) printf("trying peer %s\n", list[i].uid);
            found =
                !where(dsip, udp_sock, filename, list[i].uid, &peerip, debug);
        }
    }

    // for debugging purposes, we are going to call on loopback to test our own
    // server locally, avoiding outright the where command, this is only useful
    // for localhost debugging so another client with another UDP socket has to
    // be called here
    if (debug == 1) {
        printf("setting peerip as localhost...\n");
        fflush(NULL);
        // do make sure to set the other peer with that peerport lol
        peerip.sin_port = htons(6000);
        peerip.sin_family = AF_INET;
        // if this was a fully fledged project, you would want these
        // configurations to be definable, and also debug to not break the
        // normal functionality outright.
        inet_pton(AF_INET, "127.0.0.1", &(peerip.sin_addr));
        found = 1;
    }

    if (!found) {
        printf("no available peer for %s\n", filename);
        return 1;
    }

    char message[MAX_FILENAME + 30];
    sprintf(message, "GET %s\n", filename);

    int sock = open_port_tcp(urip, debug);
    if (sock == -1) return 1;

    if (debug == 1) {
        printf(" now sending message to establish P2P\n");
        fflush(NULL);
    }
    if (connect_and_send_message_tcp(peerip, sock, message, debug)) {
        printf("failed to send message to the peer...\n");
        close(sock);
        return 1;
    }

    if (debug == 1) {
        printf(" now receiving response for P2P server\n");
        fflush(NULL);
    }
    // the requesting side closes the connection once the reply is read
    int result = receive_file_tcp(sock, filename, debug);
    close(sock);
    return result;
}

/** unregisters user from the directory server

dsip - struct sockaddr_in corresponding to the information of the directory
server

udp-sock - int descriptor for sock binded to this process

uuid - char pointer for user id

password - char pointer for password

debug - int for debugging
*/

int unregister(struct sockaddr_in dsip, int udp_sock, char* uuid,
               char* password, int debug) {
    char msg[MESSAGE_SIZE];
    sprintf(msg, "UNR %s %s\n", uuid, password);
    if (send_message_udp(dsip, udp_sock, msg, debug)) return 1;

    if (receive_msg_udp(dsip, udp_sock, msg, sizeof(msg), debug)) return 1;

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
    if (!strncmp(reply, "OK", 2)) {
        printf("user %s unregistered successfully\n", uuid);
        return 0;
    } else if (!strncmp(reply, "NOK", 3)) {
        printf("user %s not logged in\n", uuid);
        return 1;
    } else if (!strncmp(reply, "UNR", 3)) {
        printf("user %s not registered\n", uuid);
        return 1;
    } else if (!strncmp(reply, "WRP", 3)) {
        // nao percebo como eh que isto acontece se eh o nosso programa a
        // guardar a password
        printf("wrong password\n");
        return 1;
    }
    printf("invalid status\n");
    return 1;
}

/** logs out of the directory server

dsip - struct sockaddr_in corresponding to the information of the directory
server

udp-sock - int descriptor for sock binded to this process

uuid - char pointer for user id

password - char pointer for password

debug - int for debugging
*/
int logout(struct sockaddr_in dsip, int udp_sock, char* uuid, char* password,
           int debug) {
    char msg[MESSAGE_SIZE];
    sprintf(msg, "LOU %s %s\n", uuid, password);
    if (send_message_udp(dsip, udp_sock, msg, debug)) return 1;

    if (receive_msg_udp(dsip, udp_sock, msg, sizeof(msg), debug)) return 1;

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
    if (!strncmp(reply, "OK", 2)) {
        printf("user %s logged out successfully\n", uuid);
        return 0;
    } else if (!strncmp(reply, "NLG", 3)) {
        printf("user %s not logged in\n", uuid);
        return 1;
    } else if (!strncmp(reply, "UNR", 3)) {
        printf("user %s not registered\n", uuid);
        return 1;
    } else if (!strncmp(reply, "WRP", 3)) {
        // nao percebo como eh que isto acontece se eh o nosso programa a
        // guardar a password
        printf("wrong password\n");
        return 1;
    }
    printf("invalid status\n");
    return 1;
}
