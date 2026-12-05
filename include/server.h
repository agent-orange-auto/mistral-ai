#ifndef SERVER_H
#define SERVER_H

#include <arpa/inet.h>
#include <netinet/in.h>
#include <stdint.h>

typedef struct {
    uint16_t port;
    struct in_addr bind_addr;
    int max_connections;
    int connection_timeout_sec;
} server_options;

int server_run(const server_options *opts);

#endif
