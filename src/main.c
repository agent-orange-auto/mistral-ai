#include <stdio.h>

#include "config.h"
#include "server.h"

int main(int argc, char **argv)
{
    const char *path = (argc > 1) ? argv[1] : "server.ini";
    config cfg;

    if (config_load(&cfg, path) != 0) {
        fprintf(stderr, "cannot read config file: %s\n", path);
        return 1;
    }
    const char *port = config_get(&cfg, "server.port");

    if (!port) {
        fprintf(stderr, "missing server.port in %s\n", path);
        return 1;
    }
    printf("Listening on port %s\n", port);
    fflush(stdout);
    return server_run(port) == 0 ? 0 : 1;
}
