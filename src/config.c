#include "config.h"

#include <ctype.h>
#include <errno.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static void set_error(config_error *err, int line, const char *fmt, ...)
{
    if (!err)
        return;
    va_list ap;

    va_start(ap, fmt);
    vsnprintf(err->message, sizeof(err->message), fmt, ap);
    va_end(ap);
    err->line = line;
}

static int copy_trimmed(char *dst, size_t cap, const char *src)
{
    const char *start = src;
    const char *end = src + strlen(src);

    while (start < end && isspace((unsigned char)*start))
        start++;
    while (end > start && isspace((unsigned char)end[-1]))
        end--;
    size_t len = (size_t)(end - start);

    if (len >= cap)
        return -1;
    memcpy(dst, start, len);
    dst[len] = '\0';
    return 0;
}

static int find_duplicate(const config *cfg, const char *full_key)
{
    for (size_t i = 0; i < cfg->count; i++) {
        if (strcmp(cfg->entries[i].key, full_key) == 0)
            return 1;
    }
    return 0;
}

static int handle_line(config *cfg, char *section, char *line, int line_no,
                       config_error *err)
{
    char *s = line;

    while (*s && isspace((unsigned char)*s))
        s++;
    if (*s == '\0' || *s == '#' || *s == ';')
        return 0;
    if (*s == '[') {
        char *close = strchr(s, ']');

        if (!close) {
            set_error(err, line_no, "unterminated section header");
            return -1;
        }
        *close = '\0';
        if (copy_trimmed(section, CONFIG_MAX_KEY, s + 1) != 0) {
            set_error(err, line_no, "section name too long");
            return -1;
        }
        return 0;
    }
    char *eq = strchr(s, '=');

    if (!eq) {
        set_error(err, line_no, "expected \"key = value\"");
        return -1;
    }
    *eq = '\0';
    char key[CONFIG_MAX_KEY];
    char value[CONFIG_MAX_VALUE];

    if (copy_trimmed(key, sizeof(key), s) != 0) {
        set_error(err, line_no, "key too long");
        return -1;
    }
    if (key[0] == '\0') {
        set_error(err, line_no, "empty key");
        return -1;
    }
    if (copy_trimmed(value, sizeof(value), eq + 1) != 0) {
        set_error(err, line_no, "value too long");
        return -1;
    }
    char full[CONFIG_MAX_KEY * 2 + 2];
    size_t pos = 0;

    if (section[0] != '\0') {
        size_t slen = strlen(section);

        memcpy(full, section, slen);
        pos = slen;
        full[pos++] = '.';
    }
    size_t klen = strlen(key);

    memcpy(full + pos, key, klen + 1);
    if (find_duplicate(cfg, full)) {
        set_error(err, line_no, "duplicate key \"%s\"", full);
        return -1;
    }
    if (cfg->count >= CONFIG_MAX_ENTRIES) {
        set_error(err, line_no, "too many entries (max %d)",
                  CONFIG_MAX_ENTRIES);
        return -1;
    }
    config_entry *e = &cfg->entries[cfg->count++];

    memcpy(e->key, full, klen + pos + 1);
    memcpy(e->value, value, strlen(value) + 1);
    return 0;
}

int config_parse_string(config *cfg, const char *text, config_error *err)
{
    char section[CONFIG_MAX_KEY] = "";
    char line[CONFIG_MAX_LINE];
    int line_no = 0;

    cfg->count = 0;
    const char *p = text;
    while (*p != '\0') {
        line_no++;
        const char *nl = strchr(p, '\n');
        size_t n = nl ? (size_t)(nl - p) : strlen(p);

        if (n >= sizeof(line)) {
            set_error(err, line_no, "line too long (max %d characters)",
                      CONFIG_MAX_LINE - 1);
            return -1;
        }
        memcpy(line, p, n);
        line[n] = '\0';
        if (handle_line(cfg, section, line, line_no, err) != 0)
            return -1;
        if (!nl)
            break;
        p = nl + 1;
    }
    return 0;
}

int config_load(config *cfg, const char *path, config_error *err)
{
    FILE *fp = fopen(path, "rb");

    if (!fp) {
        set_error(err, 0, "cannot open file: %s", strerror(errno));
        return -1;
    }
    size_t cap = 4096;
    size_t len = 0;
    char *buf = malloc(cap);

    if (!buf) {
        fclose(fp);
        set_error(err, 0, "out of memory");
        return -1;
    }
    size_t n;
    while ((n = fread(buf + len, 1, cap - len - 1, fp)) > 0) {
        len += n;
        if (len > CONFIG_MAX_SIZE) {
            free(buf);
            fclose(fp);
            set_error(err, 0, "file too large (max %d bytes)",
                      CONFIG_MAX_SIZE);
            return -1;
        }
        if (cap - len < 2) {
            cap *= 2;
            char *tmp = realloc(buf, cap);

            if (!tmp) {
                free(buf);
                fclose(fp);
                set_error(err, 0, "out of memory");
                return -1;
            }
            buf = tmp;
        }
    }
    if (ferror(fp)) {
        free(buf);
        fclose(fp);
        set_error(err, 0, "read error: %s", strerror(errno));
        return -1;
    }
    buf[len] = '\0';
    fclose(fp);
    return config_parse_string(cfg, buf, err);
}

const char *config_get(const config *cfg, const char *key)
{
    for (size_t i = 0; i < cfg->count; i++) {
        if (strcmp(cfg->entries[i].key, key) == 0)
            return cfg->entries[i].value;
    }
    return NULL;
}
