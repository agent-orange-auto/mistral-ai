#include "server.h"

#include "thread_list.h"

#include <arpa/inet.h>
#include <errno.h>
#include <netinet/in.h>
#include <pthread.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <unistd.h>

typedef struct {
    int fd;
} connection_task;

static volatile sig_atomic_t g_running = 1;
static int g_listen_fd = -1;

static void handle_signal(int sig)
{
    (void)sig;
    g_running = 0;
    if (g_listen_fd >= 0)
        close(g_listen_fd);
}

static void install_signal_handlers(void)
{
    struct sigaction sa;

    memset(&sa, 0, sizeof(sa));
    sa.sa_handler = handle_signal;
    sigemptyset(&sa.sa_mask);
    sa.sa_flags = 0;
    sigaction(SIGINT, &sa, NULL);
    sigaction(SIGTERM, &sa, NULL);
}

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
    thread_list_remove(pthread_self());
    pthread_detach(pthread_self());
    return NULL;
}

static void spawn_connection_thread(int client_fd)
{
    connection_task *task = malloc(sizeof(*task));

    if (!task) {
        close(client_fd);
        return;
    }
    task->fd = client_fd;
    pthread_t tid;

    if (pthread_create(&tid, NULL, handle_connection, task) != 0) {
        perror("pthread_create");
        close(client_fd);
        free(task);
        return;
    }
    pthread_detach(tid);
    thread_list_add(tid);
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
    g_listen_fd = server_fd;
    install_signal_handlers();
    while (g_running) {
        int client_fd = accept(server_fd, NULL, NULL);

        if (!g_running)
            break;
        if (client_fd < 0) {
            if (errno == EBADF || errno == EINVAL)
                break;
            perror("accept");
            continue;
        }
        spawn_connection_thread(client_fd);
    }
    size_t active = thread_list_count();

    if (active > 0)
        printf("Waiting for %zu connection thread(s)\n", active);
    thread_list_join_all();
    if (g_listen_fd >= 0) {
        close(g_listen_fd);
        g_listen_fd = -1;
    }
    printf("Shutting down\n");
    fflush(stdout);
    return 0;
}
