#include "config.h"

#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static void copy_trimmed(char *dst, size_t cap, const char *src)
{
    const char *start = src;
    const char *end = src + strlen(src);

    while (start < end && isspace((unsigned char)*start))
        start++;
    while (end > start && isspace((unsigned char)end[-1]))
        end--;
    size_t len = (size_t)(end - start);
    if (len >= cap)
        len = cap - 1;
    memcpy(dst, start, len);
    dst[len] = '\0';
}

static void handle_line(config *cfg, char *section, char *line)
{
    char *s = line;

    while (*s && isspace((unsigned char)*s))
        s++;
    if (*s == '\0' || *s == '#' || *s == ';')
        return;
    if (*s == '[') {
        char *close = strchr(s, ']');

        if (close) {
            *close = '\0';
            copy_trimmed(section, CONFIG_MAX_KEY, s + 1);
        }
        return;
    }
    char *eq = strchr(s, '=');

    if (!eq)
        return;
    *eq = '\0';
    char key[CONFIG_MAX_KEY];
    char value[CONFIG_MAX_VALUE];

    copy_trimmed(key, sizeof(key), s);
    copy_trimmed(value, sizeof(value), eq + 1);
    if (key[0] == '\0' || cfg->count >= CONFIG_MAX_ENTRIES)
        return;
    config_entry *e = &cfg->entries[cfg->count++];

    if (section[0] != '\0') {
        char full[CONFIG_MAX_KEY * 2];

        snprintf(full, sizeof(full), "%s.%s", section, key);
        copy_trimmed(e->key, sizeof(e->key), full);
    } else {
        copy_trimmed(e->key, sizeof(e->key), key);
    }
    copy_trimmed(e->value, sizeof(e->value), value);
}

int config_parse_string(config *cfg, const char *text)
{
    char section[CONFIG_MAX_KEY] = "";
    char line[512];

    cfg->count = 0;
    const char *p = text;
    while (*p != '\0') {
        const char *nl = strchr(p, '\n');
        size_t n = nl ? (size_t)(nl - p) : strlen(p);

        if (n < sizeof(line)) {
            memcpy(line, p, n);
            line[n] = '\0';
            handle_line(cfg, section, line);
        }
        if (!nl)
            break;
        p = nl + 1;
    }
    return 0;
}

int config_load(config *cfg, const char *path)
{
    FILE *fp = fopen(path, "rb");

    if (!fp)
        return -1;
    size_t cap = 4096;
    size_t len = 0;
    char *buf = malloc(cap);

    if (!buf) {
        fclose(fp);
        return -1;
    }
    size_t n;
    while ((n = fread(buf + len, 1, cap - len - 1, fp)) > 0) {
        len += n;
        if (cap - len < 2) {
            cap *= 2;
            char *tmp = realloc(buf, cap);

            if (!tmp) {
                free(buf);
                fclose(fp);
                return -1;
            }
            buf = tmp;
        }
    }
    buf[len] = '\0';
    fclose(fp);
    int rc = config_parse_string(cfg, buf);

    free(buf);
    return rc;
}

const char *config_get(const config *cfg, const char *key)
{
    for (size_t i = 0; i < cfg->count; i++) {
        if (strcmp(cfg->entries[i].key, key) == 0)
            return cfg->entries[i].value;
    }
    return NULL;
}
