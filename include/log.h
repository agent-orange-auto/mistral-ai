#ifndef LOG_H
#define LOG_H

#include <stddef.h>

typedef enum {
    LOG_INFO,
    LOG_WARN,
    LOG_ERROR
} log_level;

void log_set_level(log_level level);
log_level log_level_from_string(const char *name);
void log_message(log_level level, const char *fmt, ...);
void log_errno(log_level level, const char *context);
const char *log_sanitize(char *dst, size_t dstcap, const char *src);

#endif
