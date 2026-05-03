/* instruction.c - instruction table and encoding */
#include "instruction.h"
#include <string.h>
#include <ctype.h>
#include <stdlib.h>

#define OPCNT 16

static InstDef inst_list[OPCNT] = {
    {"mov",  0, 0,  2, {1,1,0,1}, {0,1,0,1}},
    {"cmp",  1, 0,  2, {1,1,0,1}, {1,1,0,1}},
    {"add",  2, 10, 2, {1,1,0,1}, {0,1,0,1}},
    {"sub",  2, 11, 2, {1,1,0,1}, {0,1,0,1}},
    {"lea",  4, 0,  2, {0,1,0,0}, {0,1,0,1}},
    {"clr",  5, 10, 1, {0,0,0,0}, {0,1,0,1}},
    {"not",  5, 11, 1, {0,0,0,0}, {0,1,0,1}},
    {"inc",  5, 12, 1, {0,0,0,0}, {0,1,0,1}},
    {"dec",  5, 13, 1, {0,0,0,0}, {0,1,0,1}},
    {"jmp",  9, 10, 1, {0,0,0,0}, {0,1,1,0}},
    {"bne",  9, 11, 1, {0,0,0,0}, {0,1,1,0}},
    {"jsr",  9, 12, 1, {0,0,0,0}, {0,1,1,0}},
    {"red",  12, 0, 1, {0,0,0,0}, {0,1,0,1}},
    {"prn",  13, 0, 1, {0,0,0,0}, {1,1,0,1}},
    {"rts",  14, 0, 0, {0,0,0,0}, {0,0,0,0}},
    {"stop", 15, 0, 0, {0,0,0,0}, {0,0,0,0}}
};

static const char *directives[] = {
    ".data", ".string", ".entry", ".extern", NULL
};

static const char *registers[] = {
    "r0","r1","r2","r3","r4","r5","r6","r7", NULL
};

int inst_lookup(const char *name)
{
    int i;
    for (i = 0; i < OPCNT; i++) {
        if (strcmp(inst_list[i].nm, name) == 0)
            return i;
    }
    return -1;
}

int inst_is_reserved(const char *name)
{
    int i;
    for (i = 0; i < OPCNT; i++) {
        if (strcmp(inst_list[i].nm, name) == 0)
            return 1;
    }
    for (i = 0; directives[i] != NULL; i++) {
        if (strcmp(directives[i], name) == 0)
            return 1;
        /* also check without dot */
        if (strcmp(directives[i] + 1, name) == 0)
            return 1;
    }
    for (i = 0; registers[i] != NULL; i++) {
        if (strcmp(registers[i], name) == 0)
            return 1;
    }
    return 0;
}

InstDef *inst_get(int idx)
{
    if (idx < 0 || idx >= OPCNT) return NULL;
    return &inst_list[idx];
}

int inst_parse_mode(const char *arg, int *regnum, int *immval, char *label)
{
    int i;
    const char *p;

    if (arg == NULL || arg[0] == '\0') return -1;

    if (arg[0] == '#') {
        /* immediate */
        p = arg + 1;
        if (*p == '+' || *p == '-' || isdigit((unsigned char)*p)) {
            *immval = atoi(p);
            return MODE_IMM;
        }
        return -1;
    }

    if (arg[0] == '%') {
        /* relative */
        if (label) {
            strncpy(label, arg + 1, MAX_ARG - 1);
            label[MAX_ARG - 1] = '\0';
        }
        return MODE_REL;
    }

    /* check register */
    if (arg[0] == 'r' && arg[1] >= '0' && arg[1] <= '7' && arg[2] == '\0') {
        *regnum = arg[1] - '0';
        return MODE_REG;
    }

    /* direct (label) */
    if (isalpha((unsigned char)arg[0])) {
        for (i = 1; arg[i]; i++) {
            if (!isalnum((unsigned char)arg[i])) return -1;
        }
        if (label) {
            strncpy(label, arg, MAX_ARG - 1);
            label[MAX_ARG - 1] = '\0';
        }
        return MODE_DIR;
    }

    return -1;
}

int inst_num_words(int idx, int src_mode, int dst_mode)
{
    InstDef *d = inst_get(idx);
    if (!d) return 1;

    if (d->nops == 0) return 1;

    if (d->nops == 1) {
        /* only dst */
        return 1 + 1; /* always one extra word for dst */
    }

    /* 2 operands */
    return 1 + 1 + 1; /* always first + src_word + dst_word, no register sharing */
}

unsigned short inst_encode_first(int idx, int src_mode, int dst_mode)
{
    InstDef *d = inst_get(idx);
    unsigned short w;
    if (!d) return 0;
    w  = (unsigned short)((d->oc & 0xF) << 8);
    w |= (unsigned short)((d->fn & 0xF) << 4);
    w |= (unsigned short)((src_mode & 0x3) << 2);
    w |= (unsigned short)(dst_mode & 0x3);
    return w;
}
