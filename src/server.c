#include "server.h"

#include "log.h"
#include "stats.h"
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
#include <sys/time.h>
#include <time.h>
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
    signal(SIGPIPE, SIG_IGN);
}

static void *handle_connection(void *arg)
{
    connection_task *task = arg;
    struct sockaddr_in peer;
    socklen_t len = sizeof(peer);
    char host[INET_ADDRSTRLEN] = "unknown";

    if (getpeername(task->fd, (struct sockaddr *)&peer, &len) == 0)
        inet_ntop(AF_INET, &peer.sin_addr, host, sizeof(host));
    log_message(LOG_INFO, "connection from %s:%d", host,
                ntohs(peer.sin_port));
    close(task->fd);
    free(task);
    stats_dec_active();
    thread_list_remove(pthread_self());
    pthread_detach(pthread_self());
    return NULL;
}

static void apply_connection_timeouts(int client_fd, int timeout_sec)
{
    struct timeval tv;

    tv.tv_sec = timeout_sec;
    tv.tv_usec = 0;
    setsockopt(client_fd, SOL_SOCKET, SO_RCVTIMEO, &tv, sizeof(tv));
    setsockopt(client_fd, SOL_SOCKET, SO_SNDTIMEO, &tv, sizeof(tv));
}

static void spawn_connection_thread(int client_fd)
{
    connection_task *task = malloc(sizeof(*task));

    if (!task) {
        log_errno(LOG_ERROR, "connection task allocation failed");
        close(client_fd);
        return;
    }
    task->fd = client_fd;
    pthread_t tid;

    if (pthread_create(&tid, NULL, handle_connection, task) != 0) {
        log_errno(LOG_ERROR, "pthread_create");
        close(client_fd);
        free(task);
        return;
    }
    thread_list_add(tid);
    pthread_detach(tid);
    stats_inc_active();
}

static void sleep_ms(long ms)
{
    struct timespec ts;

    ts.tv_sec = ms / 1000;
    ts.tv_nsec = (ms % 1000) * 1000000L;
    nanosleep(&ts, NULL);
}

int server_run(const server_options *opts)
{
    int server_fd = socket(AF_INET, SOCK_STREAM, 0);

    if (server_fd < 0) {
        log_errno(LOG_ERROR, "socket");
        return -1;
    }
    int yes = 1;

    setsockopt(server_fd, SOL_SOCKET, SO_REUSEADDR, &yes, sizeof(yes));
    struct sockaddr_in addr;

    memset(&addr, 0, sizeof(addr));
    addr.sin_family = AF_INET;
    addr.sin_addr = opts->bind_addr;
    addr.sin_port = htons(opts->port);
    if (bind(server_fd, (struct sockaddr *)&addr, sizeof(addr)) < 0) {
        log_errno(LOG_ERROR, "bind");
        close(server_fd);
        return -1;
    }
    if (listen(server_fd, 16) < 0) {
        log_errno(LOG_ERROR, "listen");
        close(server_fd);
        return -1;
    }
    g_listen_fd = server_fd;
    install_signal_handlers();
    long backoff_ms = 100;
    while (g_running) {
        int client_fd = accept(server_fd, NULL, NULL);

        if (!g_running)
            break;
        if (client_fd < 0) {
            if (errno == EBADF || errno == EINVAL)
                break;
            stats_inc_accept_errors();
            log_errno(LOG_ERROR, "accept");
            sleep_ms(backoff_ms);
            if (backoff_ms < 2000)
                backoff_ms *= 2;
            continue;
        }
        backoff_ms = 100;
        stats_inc_accepted();
        if (thread_list_count() >= (size_t)opts->max_connections) {
            stats_inc_rejected();
            log_message(LOG_WARN,
                        "connection rejected: max_connections=%d reached",
                        opts->max_connections);
            close(client_fd);
            continue;
        }
        if (opts->connection_timeout_sec > 0)
            apply_connection_timeouts(client_fd, opts->connection_timeout_sec);
        spawn_connection_thread(client_fd);
    }
    size_t active = thread_list_count();

    if (active > 0)
        log_message(LOG_INFO, "waiting for %zu connection thread(s)", active);
    thread_list_wait_empty();
    if (g_listen_fd >= 0) {
        close(g_listen_fd);
        g_listen_fd = -1;
    }
    stats_log_summary();
    log_message(LOG_INFO, "shutting down");
    return 0;
}
