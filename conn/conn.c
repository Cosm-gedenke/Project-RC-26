#include "conn.h"
#include <arpa/inet.h>
#include <errno.h>
#include <netinet/in.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <unistd.h>
const int MESSAGE_SIZE = 2 * FILENAME_MAX;
/** opens a port and binds to it for utilization by an app/client server
keep in mind this does MUST be kept track of to be unbinded at the end

int debug - debug integer flag for debugging
*/
int open_port_udp(int debug) {
    if (debug == 1) {
        printf("opening UDP socket");
    }

    int sock;
    struct sockaddr_in udp_address = {};

    // sets up additional necessary informatin
    udp_address.sin_family = AF_INET;  // internet address family
    udp_address.sin_addr.s_addr =
        htonl(INADDR_ANY);  // attach to all interfaces, 0.0.0.0 FIXME might
                            // need to change this, technically unsafe for a client.
    udp_address.sin_port = htons(atoi("2000"));

    if ((sock = socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP)) < 0) {
        printf(
            "failed to open UDP socket on port: %d\n consider activating debug "
            "mode or switching ports",
            2000);
    }

    int opt = 1;

    // only on debug mode, sometimes the socket can linger if not properly
    // disposed off
    if (debug == 1) {
        setsockopt(sock, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));
    }

    if (bind(sock, (struct sockaddr*)&udp_address, sizeof(udp_address)) < 0) {
        printf(
            " failed to bind to port %d over UDP, this shouldn't have happened",
            2000);
    }

    return sock;
}
/** opens a port and binds to it for utilization by an app/client server
keep in mind this does MUST be kept track of to be unbinded at the end

struct sockaddr_in urip - the struct responsible for the user client server

int debug- int debug for debugging 
*/

int open_port_tcp(struct sockaddr_in urip, int debug) {
    int sock;
    if ((sock = socket(PF_INET, SOCK_STREAM, IPPROTO_TCP)) < 0) {
        printf(
            "failed to open TCP socket on port: %d\n consider activating debug "
            "mode or switching ports",
            htons(urip.sin_port));
    }
    urip.sin_family = AF_INET;
    urip.sin_addr.s_addr = htonl(INADDR_ANY);

    int opt = 1;
    // same applies here to the UDP comment on line 29
    if (debug == 1) {
        setsockopt(sock, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));
    }

    if (bind(sock, (struct sockaddr*)&urip, sizeof(urip)) < 0) {
        printf(
            " failed to bind to port %d over TCP, this shouldn't have happened",
            htons(urip.sin_port));
    }

    // only one socket for listening ONLY to the server over tcp
    if (listen(sock, 1) < 0) {
        printf(
            "failed to listen on TCP socket, please restart or activate debug "
            "mode");
    }

    return sock;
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
        size = recvfrom(udp_sock, msg, 1024, 0, (struct sockaddr*)&dsip, &slen);

        if (size == -1) {
            if (debug == 1) {
                printf("error receiving message\n trying again: %d", errno);
            }
            // maybe make sleep less, probably not efficient, however it might
            // not be required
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

/** sends a message via tcp to the Directory Server server

dsip - struct sockaddr_in correspoding to the information of the directory
server

tcp_sock - int descriptor of the socket binded to this process

msg - char pointer corresponding to the buffer to load the message into

debug - int debug for debugging
*/

int send_message_tcp(struct sockaddr_in dsip, int tcp_sock, char* msg, int debug) {
    
    if (connect(tcp_sock, (struct sockaddr*)&dsip, sizeof(dsip)) != 0){
        printf("failed to connect to the Directory Server server");
        return 1;
    }
    int size = sizeof(msg);
    int result = send(tcp_sock, msg, size, 0);
    printf("sent message quick\n");

    if (debug == 1) {
        printf("message for versions is: \n%s\n", msg);
    }

    // this might return an error
    printf("is send crashing?\n");
    if (result != 0) {
        printf("error lol");
    }
    
    return 0;
}

int receive_message_tcp(struct sockaddr_in dsip, int tcp_sock, char* message, int debug) {
    char buffer[MESSAGE_SIZE + 1];
    printf("bazinga\n");
    int i=0;
    sprintf(message, "%s", buffer);
    return 0;
}
