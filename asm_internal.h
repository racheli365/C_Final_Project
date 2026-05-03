/* asm_internal.h - shared state between pass1 and pass2 */
#ifndef ASM_INTERNAL_H
#define ASM_INTERNAL_H

#include "common.h"
#include "emit.h"

#define MAX_EXT_REFS 512

typedef struct {
    int ic;
    int len;
    int src_mode;
    int dst_mode;
    int src_reg;
    int dst_reg;
    int src_imm;
    int dst_imm;
    char src_lbl[MAX_ARG];
    char dst_lbl[MAX_ARG];
    int inst_idx;
    int linenum;
} InstRecord;

extern BinWord    code_img[MAX_MEMORY];
extern BinWord    data_img[MAX_MEMORY];
extern InstRecord inst_recs[MAX_MEMORY];
extern int        inst_rec_count;
extern ExtRef     ext_refs[MAX_EXT_REFS];
extern int        ext_ref_count;

#endif
