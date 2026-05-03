/* main.c - assembler entry point */
#include "assembler.h"
#include <stdio.h>

int main(int argc, char *argv[])
{
    int i;

    if (argc < 2)
        return 1;

    for (i = 1; i < argc; i++) {
        asm_process(argv[i]);
    }

    return 0;
}
