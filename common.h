/* common.h - shared types, constants, and includes */
#ifndef COMMON_H
#define COMMON_H

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

#define IC_START     100
#define MAX_MEMORY   4096
#define MAX_LINE_LEN 81
#define MAX_LABEL    32
#define MAX_OP       16
#define MAX_ARG      64

#define PROP_CODE     1
#define PROP_DATA     2
#define PROP_EXTERN   4
#define PROP_ENTRY    8

typedef struct {
    unsigned short w;
    char flag; /* 'A', 'R', or 'E' */
} BinWord;

typedef struct {
    char id[MAX_LABEL];
    int  loc;
    int  props;
} TableEntry;

#endif
