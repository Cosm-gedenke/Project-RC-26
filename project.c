#include <netinet/in.h>
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/socket.h>
#include <arpa/inet.h>

// only necessary for default tests, we might get it eventually I suppose
const char DEFAULT_DS_PORT[4] = "8080";
const char DEFAULT_DS_ADDRESS[INET_ADDRSTRLEN] = "0.0.0.0";
const char DEFAULT_USER_ADDRESS[INET_ADDRSTRLEN] = "127.0.0.1";

/// usage function throws an error if the arguments aren't properly defined
static void usage(const char *argv0)
{
    fprintf(stderr, "Usage: %s -m peerport [-n DSIP][-p DSport]\n", argv0);
    exit(EXIT_FAILURE);
}

int main(int argc, char **argv)
{
    // DS server IP, emptied out
    struct sockaddr_in dsip = {};
    
    //params of optional param definition
    int DSIPdef = 0;
    int DSsockdef = 0;

    // user IP, emptied out
    struct sockaddr_in urip = {};
    int opt;

    // parses parameters for application use
    while ((opt = getopt(argc, argv, "m:n:p:")) != -1)
    {
        switch (opt)
        {
            
        //parses DS server IP
        case 'n':
            inet_pton(AF_INET, optarg, &(dsip.sin_addr));
            DSIPdef = 1;
            break;
            
        // parses DS server port
        case 'p':
            dsip.sin_port = htonl(atoi(optarg));
            DSsockdef = 1;
            break;
            
        // parses the ip port of your server
        case 'm':
            urip.sin_port = htonl(atoi(optarg));
            break;
        default:
            usage(argv[0]);
        }
    }

    if (argc - optind < 1)
    {
        fprintf(stderr, "%s: too few arguments\n", argv[0]);
        usage(argv[0]);
    }
    
    if (DSIPdef == 0) {
        inet_pton(AF_INET, DEFAULT_DS_ADDRESS, &(dsip.sin_addr));
    }
    
    if (DSIPdef == 0) {
            dsip.sin_port = htonl(atoi(DEFAULT_DS_PORT));
    }
    
    char debug_dsip_addr[INET_ADDRSTRLEN];
    char debug_dsip_sock[8];
    char debug_urip_addr[INET_ADDRSTRLEN];

    inet_ntop(AF_INET, &(dsip.sin_addr), debug_dsip_addr, INET_ADDRSTRLEN);
    inet_ntop(AF_INET, &(urip.sin_addr), debug_urip_addr, INET_ADDRSTRLEN);
    sprintf(debug_dsip_sock ,"%d",dsip.sin_port);

    printf("DEBUG, DS server ip: %s\n", debug_dsip_addr);
    printf("DEBUG, DS server socket: %s\n", debug_dsip_sock);
    printf("DEBUG, User server server ip: %s\n", debug_dsip_addr);
    return 0;
}
