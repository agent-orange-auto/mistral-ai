#ifndef CONFIG_H
#define CONFIG_H

#include <stddef.h>

#define CONFIG_MAX_ENTRIES 64
#define CONFIG_MAX_KEY 64
#define CONFIG_MAX_VALUE 64
#define CONFIG_MAX_LINE 512
#define CONFIG_MAX_SIZE (1024 * 1024)

typedef struct {
    char key[CONFIG_MAX_KEY];
    char value[CONFIG_MAX_VALUE];
} config_entry;

typedef struct {
    config_entry entries[CONFIG_MAX_ENTRIES];
    size_t count;
} config;

typedef struct {
    char message[256];
    int line;
} config_error;

int config_load(config *cfg, const char *path, config_error *err);
int config_parse_string(config *cfg, const char *text, config_error *err);
const char *config_get(const config *cfg, const char *key);

#endif
