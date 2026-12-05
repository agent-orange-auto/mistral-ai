#define _POSIX_C_SOURCE 200809L

#include "log.h"

#include <errno.h>
#include <stdarg.h>
#include <stdio.h>
#include <string.h>
#include <time.h>

static log_level g_level = LOG_INFO;

static const char *level_name(log_level level)
{
    switch (level) {
    case LOG_INFO:
        return "INFO";
    case LOG_WARN:
        return "WARN";
    case LOG_ERROR:
        return "ERROR";
    }
    return "UNKNOWN";
}

log_level log_level_from_string(const char *name)
{
    if (strcmp(name, "info") == 0)
        return LOG_INFO;
    if (strcmp(name, "warn") == 0)
        return LOG_WARN;
    if (strcmp(name, "error") == 0)
        return LOG_ERROR;
    return LOG_INFO;
}

void log_set_level(log_level level)
{
    g_level = level;
}

void log_message(log_level level, const char *fmt, ...)
{
    if (level < g_level)
        return;
    time_t now = time(NULL);
    struct tm tm;

    localtime_r(&now, &tm);
    char ts[32];

    strftime(ts, sizeof(ts), "%Y-%m-%dT%H:%M:%S", &tm);
    FILE *out = (level == LOG_INFO) ? stdout : stderr;
    va_list ap;

    fprintf(out, "%s %s ", ts, level_name(level));
    va_start(ap, fmt);
    vfprintf(out, fmt, ap);
    va_end(ap);
    fputc('\n', out);
    fflush(out);
}

void log_errno(log_level level, const char *context)
{
    log_message(level, "%s: %s", context, strerror(errno));
}

const char *log_sanitize(char *dst, size_t dstcap, const char *src)
{
    if (dstcap == 0)
        return "";
    size_t j = 0;

    for (size_t i = 0; src && src[i] != '\0'; i++) {
        unsigned char c = (unsigned char)src[i];

        if (c == '\n' || c == '\r' || c == '\t') {
            if (j + 2 > dstcap - 1)
                break;
            dst[j++] = '\\';
            dst[j++] = (c == '\n') ? 'n' : (c == '\r') ? 'r' : 't';
        } else if (c < 0x20 || c == 0x7f) {
            if (j + 4 > dstcap - 1)
                break;
            snprintf(dst + j, 5, "\\x%02x", c);
            j += 4;
        } else {
            dst[j++] = (char)c;
        }
    }
    dst[j] = '\0';
    return dst;
}
