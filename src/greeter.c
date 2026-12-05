#include <stddef.h>

#include "greeter.h"

static const char *fallback_name(const char *name)
{
    return (name && name[0] != '\0') ? name : "world";
}

const char *greet(const char *name)
{
    static const char prefix[] = "Hello, ";
    static char buf[128];
    const char *who = fallback_name(name);
    size_t i = 0;
    size_t j = 0;

    for (; i < sizeof(prefix) - 1 && j < sizeof(buf) - 1; i++, j++)
        buf[j] = prefix[i];
    for (i = 0; who[i] != '\0' && j < sizeof(buf) - 1; i++, j++)
        buf[j] = who[i];
    buf[j++] = '!';
    buf[j] = '\0';
    return buf;
}
