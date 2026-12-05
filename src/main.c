#include <stdio.h>

#include "greeter.h"

int main(int argc, char **argv)
{
    const char *name = (argc > 1) ? argv[1] : NULL;
    printf("%s\n", greet(name));
    return 0;
}
