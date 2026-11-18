#include <arpa/inet.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <unistd.h>
#include <pthread.h>

#include "../conn/conn.h"
#include "../user_api/user_api.h"
#include "../server/server.h"

/** function that runs the user client, it takes in three inputs
the directory server address information, including socket, through the
socket_addr the user client socketaddr information, currently only utilizes the
port, however might be relevant if we want to run a peer-to-peer server
eventually debug, it debugs, 1 debugs */

int run_app(struct sockaddr_in dsip, struct sockaddr_in urip, int debug) {
    char input[LINE_MAX];
    int udp_sock, tcp_sock;
    int user_logged_in = 0;
    char password[PASSWORD_LEN + 1], uuid[UUID_LEN + 1];
    // we only keep at most 10 peers, there is no specification on how many we need.
    peer_list peer_list;
    peer_list.count = 0;     
    // error message already done on the side of the function itself
    if ((udp_sock = open_port_udp(debug)) == -1) {
        exit(-1);
    }

    
    //instantiate the server
    pthread_t manager_thread;
    pthread_create(&manager_thread, NULL, server, &urip);
    // if ((tcp_sock = open_port_tcp(urip, debug)) == -1) {
    //     exit(-1);
    //   }
    // TODO for most commands check if user is logged in
    printf(
        " \ninput your command, your options are:\n login: logs your user "
        "in with your UID\n unregister: removes your user from the "
        "database\n logout: logs your "
        "account out\n publish: publishes your resource\n remove: removes "
        "the "
        "user's published resource\n list: lists all available resources\n "
        "versions: list the existing versions of resource\n "
        "where: you may see where a resource is available via filename and uuid\n"
        "exit: exits the application\n");
    while (1) {
        fgets(input, sizeof(input), stdin);
        // removes trailing input \n
        input[strcspn(input, "\n")] = '\0';

        if (debug == 1) {
            printf("this is what you have inputted \n {%s}\n", input);
        }

        char* token = strtok(input, " ");
        while (token != NULL) {
            if (debug == 1) {
                printf("this is one param being read: %s\n", token);
            }

            if (strcmp(token, "login") == 0) {
                if (debug == 1) {
                    printf("logging in...");
                }
                token = strtok(NULL, " ");

                if (!login(dsip, urip, token, debug, udp_sock, uuid,
                           password)) {
                    user_logged_in = 1;
                }
                break;

            }

            else if (strcmp(token, "unregister") == 0) {
                if (debug == 1) {
                    printf("unregistering...");
                }

                if (!unregister(dsip, udp_sock, uuid, password, debug)) {
                    user_logged_in = 0;

                    // FIXME possivelmente por password e user a zeros
                }
                break;
            }

            else if (strcmp(token, "logout") == 0) {
                if (debug == 1) {
                    printf("logging out...");
                }
                if (user_logged_in) {
                    if (!logout(dsip, udp_sock, uuid, password, debug)) {
                        user_logged_in = 0;
                        uuid[0] = password[0] = '\0';
                    }
                } else {
                    // nao sei como eh que isto pode ser uma reply do servidor
                    // sendo que nos guardamos a password
                    printf("user is not logged in\n");
                }

                break;
            }

            else if (strcmp(token, "exit") == 0) {
                if (debug == 1) {
                    printf("exiting...\n");
                }
                if (user_logged_in) {
                    printf("please log out first\n");
                } else {
                    // FIXME exit ports
                    close(udp_sock);
                    exit_app(debug);
                }
                break;
            }

            else if (strcmp(token, "publish") == 0) {
                if (!user_logged_in) {
                    printf("user should login first\n");
                    break;
                }
                if (debug == 1) {
                    printf("publishing...");
                }
                token = strtok(NULL, " ");
                publish(dsip, udp_sock, token, uuid, password, debug);
                break;

            } else if (strcmp(token, "remove") == 0) {
                if (debug == 1) {
                    printf("removing...");
                }
                token = strtok(NULL, " ");
                remove_file(dsip, udp_sock, token, uuid, password, debug);
                break;

            } else if (strcmp(token, "list") == 0) {
                if (debug == 1) {
                    printf("removing...");
                }

                list(dsip, udp_sock, debug);
                break;

            } else if (strcmp(token, "versions") == 0) {
                token = strtok(NULL, " ");
                versions(dsip, urip, token,  debug);
                break;
            } else if (strcmp(token, "where") == 0) {
                token = strtok(NULL, " ");
                where(dsip, udp_sock, token, &peer_list, debug);
                break;

            } else if (strcmp(token, "get") == 0) {
                token = strtok(NULL, " ");
                get(urip, &peer_list, token, debug);
                break;
            }

            printf("the command isn't implemented or recognized :(\n");
            break;
        }
    }
}
