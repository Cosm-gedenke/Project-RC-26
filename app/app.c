#include <arpa/inet.h>
#include <limits.h>
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <unistd.h>

#include "../conn/conn.h"
#include "../server/server.h"
#include "../user_api/user_api.h"

/** function that runs the user client, it takes in three inputs
the directory server address information, including socket, through the
socket_addr the user client socketaddr information, currently only utilizes the
port, however might be relevant if we want to run a peer-to-peer server
eventually debug, it debugs, 1 debugs */

int run_app(struct sockaddr_in dsip, struct sockaddr_in urip, int debug) {
    char input[LINE_MAX];
    int udp_sock;
    int user_logged_in = 0;
    char password[PASSWORD_LEN + 1], uuid[UUID_LEN + 1];
    if ((udp_sock = open_port_udp(debug)) == -1) {
        exit(-1);
    }

    pthread_t manager_thread;
    pthread_create(&manager_thread, NULL, server, &urip);
    printf(
        " \ninput your command, your options are:\n login: logs your user "
        "in with your UID\n unregister: removes your user from the "
        "database\n logout: logs your "
        "account out\n publish: publishes your resource\n remove: removes "
        "the "
        "user's published resource\n list: lists all available resources\n "
        "versions: list the existing versions of a resource\n "
        "exit: exits the application\n"
        "get: gets the file specified as the only parameter\n");
    while (1) {
        printf("> ");
        fflush(stdout);
        if (fgets(input, sizeof(input), stdin) == NULL) {
            // end of input (Ctrl-D or end of a piped file): log out if needed
            // and exit, otherwise the last command would run again forever
            printf("\nend of input, exiting\n");
            if (user_logged_in) logout(dsip, udp_sock, uuid, password, debug);
            pthread_cancel(manager_thread);
            pthread_join(manager_thread, NULL);
            close(udp_sock);
            exit(0);
        }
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
                    printf("logging in...\n");
                }
                if (user_logged_in) {
                    printf("user %s is already logged in, logout first\n",
                           uuid);
                    break;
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
                    printf("unregistering...\n");
                }

                if (!user_logged_in) {
                    printf("user is not logged in\n");
                    break;
                }
                if (!unregister(dsip, udp_sock, uuid, password, debug)) {
                    user_logged_in = 0;
                    uuid[0] = password[0] = '\0';
                }
                break;
            }

            else if (strcmp(token, "logout") == 0) {
                if (debug == 1) {
                    printf("logging out...\n");
                }
                if (user_logged_in) {
                    if (!logout(dsip, udp_sock, uuid, password, debug)) {
                        user_logged_in = 0;
                        uuid[0] = password[0] = '\0';
                    }
                } else {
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
                    pthread_cancel(manager_thread);
                    pthread_join(manager_thread, NULL);
                    close(udp_sock);
                    exit(0);
                }
                break;
            }

            else if (strcmp(token, "publish") == 0) {
                if (!user_logged_in) {
                    printf("user should login first\n");
                    break;
                }
                if (debug == 1) {
                    printf("publishing...\n");
                }
                token = strtok(NULL, " ");
                publish(dsip, udp_sock, token, uuid, password, debug);
                break;

            } else if (strcmp(token, "remove") == 0) {
                if (debug == 1) {
                    printf("removing...\n");
                }
                if (!user_logged_in) {
                    printf("user should login first\n");
                    break;
                }
                token = strtok(NULL, " ");
                remove_file(dsip, udp_sock, token, uuid, password, debug);
                break;

            } else if (strcmp(token, "list") == 0) {
                if (debug == 1) {
                    printf("listing...\n");
                }

                list(dsip, udp_sock, debug);
                break;

            } else if (strcmp(token, "versions") == 0) {
                if (debug == 1) {
                    printf("finding versions of file...\n");
                }
                token = strtok(NULL, " ");
                versions(dsip, urip, token, debug);
                break;
            } else if (strcmp(token, "get") == 0) {
                if (debug == 1) {
                    printf("getting file...\n");
                }
                token = strtok(NULL, " ");
                get(dsip, udp_sock, urip, token, debug);
                break;
            }

            printf("the command isn't implemented or recognized :(\n");
            break;
        }
    }
}
