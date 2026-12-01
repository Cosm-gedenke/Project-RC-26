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

int bind_server_tcp(struct sockaddr_in urip) {
    int server_sock;
    if ((server_sock = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP)) < 0) {
        printf(
            "failed to open TCP socket on port: %d\n consider activating debug "
            "mode or switching ports",
            htons(urip.sin_port));
        return -1;
    }

    // we allow the immediate reuse of the port
    int opt = 1;
    setsockopt(server_sock, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));

    if (bind(server_sock, (struct sockaddr*)&urip, sizeof(urip)) < 0) {
        printf("Failed to bind to port %u over TCP\n", ntohs(urip.sin_port));
        close(server_sock);
        return -1;
    }

    // we only accept 10 concurrent listens, we might allow more on the future
    if (listen(server_sock, 10) < 0) {
        printf("failed to listen to the socket");
    }

    return 0;
}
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
    udp_address.sin_addr.s_addr = htonl(
        INADDR_ANY);  // attach to all interfaces, 0.0.0.0 FIXME might
                      // need to change this, technically unsafe for a client.
    udp_address.sin_port = htons(atoi("2000"));

    if ((sock = socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP)) < 0) {
        printf(
            "failed to open UDP socket on port: %d\n consider activating debug "
            "mode or switching ports",
            2000);
        return -1;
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
        return -1;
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
    if ((sock = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP)) < 0) {
        printf(
            "failed to open TCP socket on port: %d\n consider activating debug "
            "mode or switching ports",
            htons(urip.sin_port));
        return -1;
    }

    // 1. Allow immediate reuse of the port even if in TIME_WAIT, TIME_WAIT
    // respectively has to do with kernel not allowing you to reuse the socket.
    int opt = 1;
    if (setsockopt(sock, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt)) < 0) {
        perror("setsockopt(SO_REUSEADDR) failed");
    }

    // 2. Force an immediate abortive close (RST) upon close(), skipping
    // TIME_WAIT entirely
    struct linger sl = {
        .l_onoff = 1,  // Enable linger
        .l_linger = 0  // Timeout = 0 seconds (sends RST instead of standard
                       // 4-way FIN handshake)
    };
    if (setsockopt(sock, SOL_SOCKET, SO_LINGER, &sl, sizeof(sl)) < 0) {
        perror("setsockopt(SO_LINGER) failed");
    }

    // Ensure family is AF_INET
    urip.sin_family = AF_INET;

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
    // should print failure in non debug mode
    if (debug == 1) {
        char debug_dsip_addr[INET_ADDRSTRLEN];
        inet_ntop(AF_INET, &(dsip.sin_addr), debug_dsip_addr, INET_ADDRSTRLEN);

        printf(" current Directory server info:\n");
        printf("DEBUG, DS server ip: %s\n", debug_dsip_addr);
        printf("DEBUG, DS server socket: %d\n", ntohs(dsip.sin_port));
        printf(" now sending message, '%s' to the udp server...\n", msg);
        fflush(NULL);
    }

    ssize_t len = strlen(msg);
    int result = sendto(udp_sock, msg, len, 0, (const struct sockaddr*)&dsip,
                        sizeof(dsip));
    if (result == -1) {
        if (debug == 1) {
            printf("error: %d\n", errno);
        }
        printf("message failed to send, please try again later\n");
        return -1;
    }
    if (result != len) {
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
        // FIXME what if not input received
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

int send_message_tcp(struct sockaddr_in dsip, int tcp_sock, char* msg,
                     int debug) {
    // deve imprimir isto em nao debug mode printf("could not send the request
    // to the DS\n");
    if (debug == 1) {
        char debug_dsip_addr[INET_ADDRSTRLEN];
        inet_ntop(AF_INET, &(dsip.sin_addr), debug_dsip_addr, INET_ADDRSTRLEN);

        printf(" current Directory server info:\n");
        printf("DEBUG, DS server ip: %s\n", debug_dsip_addr);
        printf("DEBUG, DS server socket: %d\n", ntohs(dsip.sin_port));
        printf(" now sending message, '%s' to the tcp server...\n", msg);
        fflush(NULL);
    }
    if (connect(tcp_sock, (struct sockaddr*)&dsip, sizeof(dsip)) != 0) {
        printf("failed to connect: %s\n", strerror(errno));
        fflush(NULL);
        return 1;
    }

    int size = strlen(msg);
    if (debug) printf("msg %s %d\n", msg, size);
    int result = 0;
    while (result != size) {
        ssize_t sent = send(tcp_sock, msg + result, size - result, 0);

        if (sent == -1) {
            printf(
                " the socket error is wrong... it's fatal too!\n failed with "
                "errno: %d",
                errno);
            fflush(NULL);

        }

        else {
            result += sent;
        }

        if (debug) printf("result %d\n", result);
    }
    if (debug == 1) {
        printf("message for versions is: \n%s and size: %d ", msg, size);
    }

    return 0;
}

int receive_message_tcp(int tcp_sock, char** message_out, int debug) {
    // sould print this printf("could not receive the reply from the DS\n"); in
    // non debug mode
    size_t capacity = 64;
    size_t total_received = 0;

    char* buffer = malloc(capacity);
    if (!buffer) return -1;

    while (1) {
        // Leave room for null terminator
        if (total_received + 1 >= capacity) {
            size_t new_capacity = capacity * 2;
            char* tmp = realloc(buffer, new_capacity);
            if (!tmp) {
                free(buffer);
                return -1;
            }
            buffer = tmp;
            capacity = new_capacity;
        }

        // Read up to remaining allocated space (minus 1 for '\0')
        ssize_t bytes_read = recv(tcp_sock, buffer + total_received,
                                  capacity - total_received - 1, 0);
        if (bytes_read < 0) {
            free(buffer);
            return -1;
        }
        if (bytes_read == 0) {
            // Connection closed by peer
            break;
        }

        size_t prev_len = total_received;
        total_received += bytes_read;
        buffer[total_received] = '\0';

        // Check if newline was received in the newest chunk
        char* newline_pos = memchr(buffer + prev_len, '\n', bytes_read);
        if (newline_pos != NULL) {
            *newline_pos = '\0';
            break;
        }
        // TODO have to put a limit in received message
    }

    buffer[total_received] = '\0';

    if (debug) {
        printf("here is received buffer: %s\n", buffer);
    }
    *message_out = buffer;

    return 0;
}

int receive_message_tcp_server(int tcp_sock, char** message_out, int debug) {
    size_t capacity = 64;
    size_t total_received = 0;

    char* buffer = malloc(capacity);
    if (!buffer) return -1;

    // we do a for loop because this can lead to Denial of service if we
    // assume that the server isn't going to break anything, however
    // this won't happen for the case of a server getting information from
    // a server.
    for (int i = 0; i < 100; i++) {
        // Leave room for null terminator
        if (total_received + 1 >= capacity) {
            size_t new_capacity = capacity * 2;
            char* tmp = realloc(buffer, new_capacity);
            if (!tmp) {
                free(buffer);
                return -1;
            }
            buffer = tmp;
            capacity = new_capacity;
        }

        // Read up to remaining allocated space (minus 1 for '\0')
        ssize_t bytes_read = recv(tcp_sock, buffer + total_received,
                                  capacity - total_received - 1, 0);
        if (bytes_read < 0) {
            free(buffer);
            return -1;
        }
        if (bytes_read == 0) {
            // Connection closed by peer
            break;
        }

        size_t prev_len = total_received;
        total_received += bytes_read;
        buffer[total_received] = '\0';

        // Check if newline was received in the newest chunk
        char* newline_pos = memchr(buffer + prev_len, '\n', bytes_read);
        if (newline_pos != NULL) {
            *newline_pos = '\0';
            break;
        }
    }

    buffer[total_received] = '\0';

    if (debug) {
        printf("here is received buffer: %s\n", buffer);
    }
    *message_out = buffer;
    return 0;
}
/** reads exactly n bytes from sock into buf, retrying on short reads

returns 0 on success, -1 on error or if the connection closed early */

int read_exact(int sock, char* buf, size_t n) {
    // TODO maybe put this in conn.c
    size_t total = 0;
    while (total < n) {
        ssize_t r = read(sock, buf + total, n - total);
        if (r < 0) {
            if (errno == EINTR) continue;
            return -1;
        }
        if (r == 0) return -1;  // peer closed before sending everything
        total += r;
    }
    return 0;
}

int send_message_tcp_server(struct sockaddr_in dsip, int tcp_sock, char* msg,
                     int debug) {
    // deve imprimir isto em nao debug mode printf("could not send the request
    // to the DS\n");
    if (debug == 1) {
        char debug_dsip_addr[INET_ADDRSTRLEN];
        inet_ntop(AF_INET, &(dsip.sin_addr), debug_dsip_addr, INET_ADDRSTRLEN);

        printf(" current Directory server info:\n");
        printf("DEBUG, DS server ip: %s\n", debug_dsip_addr);
        printf("DEBUG, DS server socket: %d\n", ntohs(dsip.sin_port));
        printf(" now sending message, '%s' to the tcp server...\n", msg);
        fflush(NULL);
    }

    int size = strlen(msg);
    if (debug) printf("msg %s %d\n", msg, size);
    int result = 0;
    while (result != size) {
        ssize_t sent = send(tcp_sock, msg + result, size - result, 0);

        if (sent == -1) {
            printf(
                " the socket error is wrong... it's fatal too!\n failed with "
                "errno: %d",
                errno);
            fflush(NULL);

        }

        else {
            result += sent;
        }

        if (debug) printf("result %d\n", result);
    }
    if (debug == 1) {
        printf("message for versions is: \n%s and size: %d ", msg, size);
    }

    return 0;
}
