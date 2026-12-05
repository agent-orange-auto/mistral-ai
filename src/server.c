#include "server.h"

#include <arpa/inet.h>
#include <netinet/in.h>
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <unistd.h>

typedef struct {
    int fd;
} connection_task;

static void *handle_connection(void *arg)
{
    connection_task *task = arg;
    struct sockaddr_in peer;
    socklen_t len = sizeof(peer);
    char host[INET_ADDRSTRLEN] = "unknown";

    if (getpeername(task->fd, (struct sockaddr *)&peer, &len) == 0)
        inet_ntop(AF_INET, &peer.sin_addr, host, sizeof(host));
    printf("Connection from %s:%d\n", host, ntohs(peer.sin_port));
    fflush(stdout);
    close(task->fd);
    free(task);
    return NULL;
}

int server_run(const char *port)
{
    int server_fd = socket(AF_INET, SOCK_STREAM, 0);

    if (server_fd < 0) {
        perror("socket");
        return -1;
    }
    int yes = 1;

    setsockopt(server_fd, SOL_SOCKET, SO_REUSEADDR, &yes, sizeof(yes));
    struct sockaddr_in addr;

    memset(&addr, 0, sizeof(addr));
    addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = htonl(INADDR_ANY);
    addr.sin_port = htons((uint16_t)atoi(port));
    if (bind(server_fd, (struct sockaddr *)&addr, sizeof(addr)) < 0) {
        perror("bind");
        close(server_fd);
        return -1;
    }
    if (listen(server_fd, 16) < 0) {
        perror("listen");
        close(server_fd);
        return -1;
    }
    for (;;) {
        int client_fd = accept(server_fd, NULL, NULL);

        if (client_fd < 0) {
            perror("accept");
            continue;
        }
        connection_task *task = malloc(sizeof(*task));

        if (!task) {
            close(client_fd);
            continue;
        }
        task->fd = client_fd;
        pthread_t tid;

        if (pthread_create(&tid, NULL, handle_connection, task) != 0) {
            perror("pthread_create");
            close(client_fd);
            free(task);
            continue;
        }
        pthread_detach(tid);
    }
}
