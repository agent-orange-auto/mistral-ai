#include <arpa/inet.h>
#include <errno.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>

#include "config.h"
#include "log.h"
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

static int check_config_file(const char *path)
{
    struct stat st;

    if (stat(path, &st) != 0) {
        log_errno(LOG_ERROR, "cannot stat config file");
        return -1;
    }
    if (!S_ISREG(st.st_mode)) {
        log_message(LOG_ERROR, "config file is not a regular file: %s", path);
        return -1;
    }
    if (st.st_mode & (S_IWGRP | S_IWOTH)) {
        log_message(LOG_ERROR,
                    "config file is group/world writable: %s", path);
        return -1;
    }
    return 0;
}

static int load_options(config *cfg, server_options *opts,
                        const char *port_str, const char *bind_str)
{
    long port;

    if (parse_long(port_str, 1, 65535, &port) != 0) {
        log_message(LOG_ERROR, "invalid server.port: \"%s\" (expected 1-65535)",
                    port_str);
        return -1;
    }
    opts->port = (uint16_t)port;
    if (inet_pton(AF_INET, bind_str, &opts->bind_addr) != 1) {
        log_message(LOG_ERROR, "invalid server.bind_address: \"%s\"", bind_str);
        return -1;
    }
    long max_connections = 64;
    const char *mc = config_get(cfg, "server.max_connections");

    if (mc && parse_long(mc, 1, 1000000, &max_connections) != 0) {
        log_message(LOG_ERROR, "invalid server.max_connections: \"%s\"", mc);
        return -1;
    }
    opts->max_connections = (int)max_connections;
    long timeout = 30;
    const char *ct = config_get(cfg, "server.connection_timeout");

    if (ct && parse_long(ct, 0, 86400, &timeout) != 0) {
        log_message(LOG_ERROR, "invalid server.connection_timeout: \"%s\"", ct);
        return -1;
    }
    opts->connection_timeout_sec = (int)timeout;
    return 0;
}

static int load_log_level(config *cfg)
{
    const char *level = config_get(cfg, "server.log_level");

    if (!level) {
        log_set_level(LOG_INFO);
        return 0;
    }
    if (strcmp(level, "info") != 0 && strcmp(level, "warn") != 0
        && strcmp(level, "error") != 0) {
        log_message(LOG_ERROR,
                    "invalid server.log_level: \"%s\" (info, warn, error)",
                    level);
        return -1;
    }
    log_set_level(log_level_from_string(level));
    return 0;
}

int main(int argc, char **argv)
{
    const char *path = (argc > 1) ? argv[1] : "server.ini";

    if (check_config_file(path) != 0)
        return 1;
    config cfg;
    config_error err;

    if (config_load(&cfg, path, &err) != 0) {
        if (err.line > 0)
            log_message(LOG_ERROR, "config error in %s, line %d: %s",
                        path, err.line, err.message);
        else
            log_message(LOG_ERROR, "config error in %s: %s", path,
                        err.message);
        return 1;
    }
    if (load_log_level(&cfg) != 0)
        return 1;
    const char *port_str = config_get(&cfg, "server.port");

    if (!port_str) {
        log_message(LOG_ERROR, "missing server.port in %s", path);
        return 1;
    }
    const char *bind_str = config_get(&cfg, "server.bind_address");

    if (!bind_str)
        bind_str = "127.0.0.1";
    server_options opts;

    memset(&opts, 0, sizeof(opts));
    if (load_options(&cfg, &opts, port_str, bind_str) != 0)
        return 1;
    log_message(LOG_INFO, "listening on %s:%u (max_connections=%d, "
                "connection_timeout=%ds)", bind_str, (unsigned)opts.port,
                opts.max_connections, opts.connection_timeout_sec);
    return server_run(&opts);
}
