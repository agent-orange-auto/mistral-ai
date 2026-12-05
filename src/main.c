#include <arpa/inet.h>
#include <errno.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "config.h"
#include "server.h"

static int parse_long(const char *s, long min, long max, long *out)
{
    char *end;

    errno = 0;
    long v = strtol(s, &end, 10);

    if (errno != 0 || end == s || *end != '\0' || v < min || v > max)
        return -1;
    *out = v;
    return 0;
}

static int load_options(config *cfg, server_options *opts,
                        const char *port_str, const char *bind_str)
{
    long port;

    if (parse_long(port_str, 1, 65535, &port) != 0) {
        fprintf(stderr, "invalid server.port: \"%s\" (expected 1-65535)\n",
                port_str);
        return -1;
    }
    opts->port = (uint16_t)port;
    if (inet_pton(AF_INET, bind_str, &opts->bind_addr) != 1) {
        fprintf(stderr, "invalid server.bind_address: \"%s\"\n", bind_str);
        return -1;
    }
    long max_connections = 64;
    const char *mc = config_get(cfg, "server.max_connections");

    if (mc && parse_long(mc, 1, 1000000, &max_connections) != 0) {
        fprintf(stderr, "invalid server.max_connections: \"%s\"\n", mc);
        return -1;
    }
    opts->max_connections = (int)max_connections;
    long timeout = 30;
    const char *ct = config_get(cfg, "server.connection_timeout");

    if (ct && parse_long(ct, 0, 86400, &timeout) != 0) {
        fprintf(stderr, "invalid server.connection_timeout: \"%s\"\n", ct);
        return -1;
    }
    opts->connection_timeout_sec = (int)timeout;
    return 0;
}

int main(int argc, char **argv)
{
    const char *path = (argc > 1) ? argv[1] : "server.ini";
    config cfg;

    if (config_load(&cfg, path) != 0) {
        fprintf(stderr, "cannot read config file: %s\n", path);
        return 1;
    }
    const char *port_str = config_get(&cfg, "server.port");

    if (!port_str) {
        fprintf(stderr, "missing server.port in %s\n", path);
        return 1;
    }
    const char *bind_str = config_get(&cfg, "server.bind_address");

    if (!bind_str)
        bind_str = "127.0.0.1";
    server_options opts;

    memset(&opts, 0, sizeof(opts));
    if (load_options(&cfg, &opts, port_str, bind_str) != 0)
        return 1;
    printf("Listening on %s:%u\n", bind_str, (unsigned)opts.port);
    fflush(stdout);
    return server_run(&opts);
}
