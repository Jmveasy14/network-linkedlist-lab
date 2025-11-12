// serv.c
#include <netinet/in.h> // address structs
#include <arpa/inet.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <unistd.h>     // close()
#include <signal.h>     // signal()
#include <sys/socket.h>
#include <sys/types.h>
#include "list.h"

#define PORT 9001
#define ACK  "ACK"

static list_t *mylist_global = NULL;
static int clientSocket_global = -1;
static int servSockD_global   = -1;

static void clean_up(void) {
    if (mylist_global) {
        list_free(mylist_global);
        mylist_global = NULL;
    }
    if (clientSocket_global != -1) {
        close(clientSocket_global);
        clientSocket_global = -1;
    }
    if (servSockD_global != -1) {
        close(servSockD_global);
        servSockD_global = -1;
    }
}

static void handle_sigint(int sig) {
    (void)sig;
    clean_up();
    // Avoid stdio in signal handlers
    write(STDOUT_FILENO, "\nServer terminated gracefully.\n", 31);
    _exit(0);
}

static int parse_int(const char *s, int *out) {
    if (!s || !*s) return 0;
    char *end = NULL;
    long v = strtol(s, &end, 10);
    if (*end != '\0') return 0;
    *out = (int)v;
    return 1;
}

int main(int argc, char const *argv[]) {
    (void)argc; (void)argv;
    signal(SIGINT, handle_sigint);

    int n;
    int val, idx;

    // server socket
    int servSockD = socket(AF_INET, SOCK_STREAM, 0);
    if (servSockD < 0) { perror("socket"); return 1; }
    servSockD_global = servSockD;

    int enable = 1;
    if (setsockopt(servSockD, SOL_SOCKET, SO_REUSEADDR, &enable, sizeof(enable)) < 0) {
        perror("setsockopt");
    }

    struct sockaddr_in servAddr;
    memset(&servAddr, 0, sizeof(servAddr));
    servAddr.sin_family = AF_INET;
    servAddr.sin_port   = htons(PORT);
    servAddr.sin_addr.s_addr = INADDR_ANY;

    if (bind(servSockD, (struct sockaddr*)&servAddr, sizeof(servAddr)) < 0) {
        perror("bind");
        clean_up();
        return 1;
    }

    if (listen(servSockD, 1) < 0) {
        perror("listen");
        clean_up();
        return 1;
    }
    printf("Server listening on port %d...\n", PORT);

    int clientSocket = accept(servSockD, NULL, NULL);
    if (clientSocket < 0) {
        perror("accept");
        clean_up();
        return 1;
    }
    clientSocket_global = clientSocket;
    printf("Client connected.\n");

    list_t *mylist = list_alloc();
    mylist_global = mylist;

    char buf[1024];
    char sbuf[1024];

    while (1) {
        memset(buf, 0, sizeof(buf));
        n = recv(clientSocket, buf, sizeof(buf) - 1, 0);
        if (n <= 0) {
            printf("Client disconnected or recv error. Shutting down...\n");
            break;
        }

        buf[n] = '\0';
        memset(sbuf, 0, sizeof(sbuf));

        char *token = strtok(buf, " \t\r\n");
        if (!token) {
            snprintf(sbuf, sizeof(sbuf), "Error: empty command");
            if (send(clientSocket, sbuf, strlen(sbuf), 0) < 0) break;
            continue;
        }

        if (strcmp(token, "exit") == 0) {
            printf("Received 'exit'. Terminating...\n");
            clean_up();
            return 0;
        }
        else if (strcmp(token, "get_length") == 0) {
            val = list_length(mylist);
            snprintf(sbuf, sizeof(sbuf), "Length = %d", val);
        }
        else if (strcmp(token, "print") == 0) {
            char *list_str = listToString(mylist);
            // If listToString mallocs, you may need to free it; if it's static, don't.
            snprintf(sbuf, sizeof(sbuf), "%s", list_str ? list_str : "");
            // If and only if listToString returns heap memory:
            // if (list_str) free(list_str);
        }
        else if (strcmp(token, "add_front") == 0) {
            char *tval = strtok(NULL, " \t\r\n");
            if (!parse_int(tval, &val)) {
                snprintf(sbuf, sizeof(sbuf), "Error: add_front needs <value>");
            } else {
                list_add_to_front(mylist, val);
                snprintf(sbuf, sizeof(sbuf), "%s %d", ACK, val);
            }
        }
        else if (strcmp(token, "add_back") == 0) {
            char *tval = strtok(NULL, " \t\r\n");
            if (!parse_int(tval, &val)) {
                snprintf(sbuf, sizeof(sbuf), "Error: add_back needs <value>");
            } else {
                list_add_to_back(mylist, val);
                snprintf(sbuf, sizeof(sbuf), "%s %d", ACK, val);
            }
        }
        else if (strcmp(token, "add_position") == 0) {
            // NOTE: in your API, list_add_at_index returns void → don't assign it.
            char *tidx = strtok(NULL, " \t\r\n");
            char *tval = strtok(NULL, " \t\r\n");
            if (!parse_int(tidx, &idx) || !parse_int(tval, &val)) {
                snprintf(sbuf, sizeof(sbuf), "Error: add_position needs <index> <value>");
            } else {
                int len = list_length(mylist); // allowed positions: 0..len
                if (idx < 0 || idx > len) {
                    snprintf(sbuf, sizeof(sbuf), "Error: invalid index %d", idx);
                } else {
                    list_add_at_index(mylist, val, idx); // void in your list.h
                    snprintf(sbuf, sizeof(sbuf), "%s %d at index %d", ACK, val, idx);
                }
            }
        }
        else if (strcmp(token, "remove_back") == 0) {
            val = list_remove_from_back(mylist);
            if (val != -1) snprintf(sbuf, sizeof(sbuf), "Removed: %d", val);
            else           snprintf(sbuf, sizeof(sbuf), "List is empty. Nothing removed.");
        }
        else if (strcmp(token, "remove_front") == 0) {
            val = list_remove_from_front(mylist);
            if (val != -1) snprintf(sbuf, sizeof(sbuf), "Removed: %d", val);
            else           snprintf(sbuf, sizeof(sbuf), "List is empty. Nothing removed.");
        }
        else if (strcmp(token, "remove_position") == 0) {
            char *tidx = strtok(NULL, " \t\r\n");
            if (!parse_int(tidx, &idx)) {
                snprintf(sbuf, sizeof(sbuf), "Error: remove_position needs <index>");
            } else {
                val = list_remove_at_index(mylist, idx);
                if (val != -1) snprintf(sbuf, sizeof(sbuf), "Removed: %d at index %d", val, idx);
                else           snprintf(sbuf, sizeof(sbuf), "Invalid index %d or list empty.", idx);
            }
        }
        else if (strcmp(token, "get") == 0) {
            char *tidx = strtok(NULL, " \t\r\n");
            if (!parse_int(tidx, &idx)) {
                snprintf(sbuf, sizeof(sbuf), "Error: get needs <index>");
            } else {
                val = list_get_elem_at(mylist, idx);
                if (val != -1) snprintf(sbuf, sizeof(sbuf), "Element at index %d: %d", idx, val);
                else           snprintf(sbuf, sizeof(sbuf), "Invalid index %d or list empty.", idx);
            }
        }
        else {
            snprintf(sbuf, sizeof(sbuf), "Error: Unknown command: %s", token);
        }

        if (send(clientSocket, sbuf, strlen(sbuf), 0) < 0) {
            perror("send");
            break;
        }
    }

    clean_up();
    return 0;
}
