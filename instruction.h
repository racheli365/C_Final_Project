/* instruction.h - instruction table and encoding interface */
#ifndef INSTRUCTION_H
#define INSTRUCTION_H

#include "common.h"

#define MODE_IMM  0
#define MODE_DIR  1
#define MODE_REL  2
#define MODE_REG  3

typedef struct {
    const char *nm;
    int         oc;
    int         fn;
    int         nops;
    int         sv[4]; /* valid src modes (0=no,1=yes indexed by mode) */
    int         dv[4]; /* valid dst modes */
} InstDef;

int        inst_lookup(const char *name);
int        inst_is_reserved(const char *name);
InstDef   *inst_get(int idx);
int        inst_parse_mode(const char *arg, int *regnum, int *immval, char *label);
int        inst_num_words(int idx, int src_mode, int dst_mode);
unsigned short inst_encode_first(int idx, int src_mode, int dst_mode);

#endif
