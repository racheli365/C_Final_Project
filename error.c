/* error.c - centralized error reporting */
#include "error.h"
#include <stdio.h>

static int g_count = 0;

void err_print(int line, const char *msg)
{
    printf("Error (line %d): %s\n", line, msg);
    g_count++;
}

int err_count(void)
{
    return g_count;
}

void err_reset(void)
{
    g_count = 0;
}
