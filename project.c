#include <arpa/inet.h>
#include <netdb.h>
#include <netinet/in.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/socket.h>
#include <unistd.h>

#include "app/app.h"
#include "conn/conn.h"

const char DEFAULT_DS_PORT[10] = "59000";
const char DEFAULT_DS_ADDRESS[INET_ADDRSTRLEN] = "193.136.138.142";
const char DEFAULT_USER_ADDRESS[INET_ADDRSTRLEN] = "127.0.0.1";

// usage function throws an error if the arguments aren't properly defined

static void usage(const char* argv0) {
    fprintf(
        stderr,
        "Usage: %s [-m peerport][-n DSIP][-p DSport][-d debug]\n peerport: the "
        "user client port\n DSIP: the Directory Server ip address\n DSport: "
        "the Directory Server port\n Debug: flag for debugging info\n",
        argv0);
    exit(EXIT_FAILURE);
}

int main(int argc, char** argv) {
    // DS server IP, emptied out
    struct addrinfo* res = NULL;
    struct sockaddr_in dsip = {};
    int result = getaddrinfo("tejo.tecnico.ulisboa.pt", "59000", 0, &res);
    dsip = *(struct sockaddr_in*)res->ai_addr;
    if (result != 0) {
        printf("server might be down or inaccessible\n");
        return 1;
    }

    // params of optional param definition
    int USsockdef = 0;
    int debug = 0;
    // user IP, emptied out
    struct sockaddr_in urip = {};
    // the peer server listens on every local interface
    urip.sin_family = AF_INET;
    urip.sin_addr.s_addr = htonl(INADDR_ANY);
    int opt;

    // a peer closing its connection mid-transfer must not kill the whole app;
    // with SIGPIPE ignored, send just fails with EPIPE and we handle it
    signal(SIGPIPE, SIG_IGN);

    // parses parameters for application use
    while ((opt = getopt(argc, argv, "m:n:p:d")) != -1) {
        switch (opt) {
            // parses DS server IP
            case 'n':
                inet_pton(AF_INET, optarg, &(dsip.sin_addr));
                break;

            // parses DS server port
            case 'p':
                if (!parse_port(optarg)) {
                    fprintf(stderr, "invalid DSport %s, must be 1-65535\n", optarg);
                    usage(argv[0]);
                }
                dsip.sin_port = htons(parse_port(optarg));
                break;

            // parses the ip port of your server
            case 'm':
                if (!parse_port(optarg)) {
                    fprintf(stderr, "invalid peerport %s, must be 1-65535\n", optarg);
                    usage(argv[0]);
                }
                urip.sin_port = htons(parse_port(optarg));
                USsockdef = 1;
                break;
            case 'd':
                debug = 1;
                break;
            default:
                usage(argv[0]);
                break;
        }
    }

    if (USsockdef == 0) {
        fprintf(stderr,
                "%s: too few arguments\n please define a peerport at the very "
                "least\n\n",
                argv[0]);
        usage(argv[0]);
    }

    char debug_dsip_addr[INET_ADDRSTRLEN];
    char debug_dsip_sock[8];
    char debug_urip_sock[8];

    sprintf(debug_dsip_sock, "%d", ntohs(dsip.sin_port));
    sprintf(debug_urip_sock, "%d", ntohs(urip.sin_port));

    if (debug == 1) {
        printf("DEBUG, DS server ip: %s\n", debug_dsip_addr);
        printf("DEBUG, DS server socket: %s\n", debug_dsip_sock);
        printf("DEBUG, User server socket: %s\n", debug_urip_sock);
    }

    run_app(dsip, urip, debug);
    return 0;
}
