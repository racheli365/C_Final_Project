/* pass1.c - first pass: symbol collection and instruction sizing */
#include "pass1.h"
#include "asm_internal.h"
#include "common.h"
#include "error.h"
#include "line_parser.h"
#include "instruction.h"
#include "directive.h"
#include "symbol.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

BinWord    code_img[MAX_MEMORY];
BinWord    data_img[MAX_MEMORY];
InstRecord inst_recs[MAX_MEMORY];
int        inst_rec_count;
ExtRef     ext_refs[MAX_EXT_REFS];
int        ext_ref_count;

static int is_valid_label(const char *s)
{
    int i;
    if (!isalpha((unsigned char)s[0])) return 0;
    for (i = 1; s[i]; i++) {
        if (!isalnum((unsigned char)s[i])) return 0;
    }
    if (strlen(s) > 31) return 0;
    if (inst_is_reserved(s)) return 0;
    if (strcmp(s, "mcro") == 0 || strcmp(s, "mcroend") == 0) return 0;
    return 1;
}

int do_first_pass(const char *am_path, SymTable *sym, int *icf_out, int *dcf_out)
{
    FILE    *f;
    char     line[256];
    int      linenum = 0;
    int      ic = IC_START;
    int      dc = 0;
    int      pass_errors = 0;
    LineInfo li;

    inst_rec_count = 0;

    f = fopen(am_path, "r");
    if (!f) {
        err_print(0, "cannot open .am file");
        return 1;
    }

    while (fgets(line, sizeof(line), f)) {
        linenum++;

        {
            int len = (int)strlen(line);
            if (len > 0 && line[len-1] == '\n') len--;
            if (len > 80) {
                err_print(linenum, "line exceeds 80 characters");
                pass_errors++;
            }
        }

        if (lp_is_empty(line) || lp_is_comment(line)) continue;

        lp_split(line, &li);

        if (li.operation[0] == '\0') {
            if (li.has_label) {
                /* label alone -- unusual but skip */
            }
            continue;
        }

        if (li.has_label) {
            if (!is_valid_label(li.label)) {
                char msg[128];
                sprintf(msg, "invalid label name: %s", li.label);
                err_print(linenum, msg);
                pass_errors++;
                li.has_label = 0;
            }
        }

        /* .data */
        if (strcmp(li.operation, ".data") == 0) {
            if (li.has_label) {
                if (sym_search(sym, li.label)) {
                    char msg[128];
                    sprintf(msg, "duplicate label: %s", li.label);
                    err_print(linenum, msg);
                    pass_errors++;
                } else {
                    sym_insert(sym, li.label, dc, PROP_DATA);
                }
            }
            {
                char args[256];
                int saved_dc = dc;
                if (li.arg_count == 2) {
                    sprintf(args, "%s,%s", li.arg1, li.arg2);
                } else if (li.arg_count == 1) {
                    strncpy(args, li.arg1, 255);
                    args[255] = '\0';
                } else {
                    args[0] = '\0';
                }
                if (dir_handle_data(args, data_img, &dc, linenum) != 0)
                    pass_errors++;
                (void)saved_dc;
            }
            continue;
        }

        /* .string */
        if (strcmp(li.operation, ".string") == 0) {
            if (li.has_label) {
                if (sym_search(sym, li.label)) {
                    char msg[128];
                    sprintf(msg, "duplicate label: %s", li.label);
                    err_print(linenum, msg);
                    pass_errors++;
                } else {
                    sym_insert(sym, li.label, dc, PROP_DATA);
                }
            }
            {
                char raw_args[256];
                char *p = line;
                if (li.has_label) {
                    while (*p && *p != ':') p++;
                    if (*p == ':') p++;
                }
                while (*p && isspace((unsigned char)*p)) p++;
                while (*p && !isspace((unsigned char)*p)) p++;
                while (*p && isspace((unsigned char)*p)) p++;
                strncpy(raw_args, p, 255);
                raw_args[255] = '\0';
                {
                    int rlen = (int)strlen(raw_args);
                    while (rlen > 0 && (raw_args[rlen-1] == '\n' || raw_args[rlen-1] == '\r'))
                        raw_args[--rlen] = '\0';
                }
                if (dir_handle_string(raw_args, data_img, &dc, linenum) != 0)
                    pass_errors++;
            }
            continue;
        }

        /* .entry -- skip in pass 1 */
        if (strcmp(li.operation, ".entry") == 0) {
            continue;
        }

        /* .extern */
        if (strcmp(li.operation, ".extern") == 0) {
            char args[256];
            if (li.arg_count >= 1) {
                strncpy(args, li.arg1, 255);
                args[255] = '\0';
            } else {
                args[0] = '\0';
            }
            if (dir_handle_extern(args, sym, linenum) != 0)
                pass_errors++;
            continue;
        }

        /* instruction */
        {
            int idx = inst_lookup(li.operation);
            int src_mode = 0, dst_mode = 0;
            int src_reg = 0, dst_reg = 0;
            int src_imm = 0, dst_imm = 0;
            char src_lbl[MAX_ARG];
            char dst_lbl[MAX_ARG];
            int nwords;
            int inst_ok = 1;
            InstDef *d;

            src_lbl[0] = '\0';
            dst_lbl[0] = '\0';

            if (idx < 0) {
                char msg[128];
                sprintf(msg, "unknown instruction: %s", li.operation);
                err_print(linenum, msg);
                pass_errors++;
                continue;
            }

            d = inst_get(idx);

            if (li.has_label) {
                if (sym_search(sym, li.label)) {
                    char msg[128];
                    sprintf(msg, "duplicate label: %s", li.label);
                    err_print(linenum, msg);
                    pass_errors++;
                } else {
                    sym_insert(sym, li.label, ic, PROP_CODE);
                }
            }

            if (d->nops == 0 && li.arg_count != 0) {
                err_print(linenum, "instruction takes no operands");
                pass_errors++;
                inst_ok = 0;
            } else if (d->nops == 1 && li.arg_count != 1) {
                if (li.arg_count == 0)
                    err_print(linenum, "instruction requires one operand");
                else
                    err_print(linenum, "instruction takes one operand");
                pass_errors++;
                inst_ok = 0;
            } else if (d->nops == 2 && li.arg_count != 2) {
                if (li.arg_count < 2)
                    err_print(linenum, "instruction requires two operands");
                else
                    err_print(linenum, "instruction takes two operands");
                pass_errors++;
                inst_ok = 0;
            }

            if (!inst_ok) {
                code_img[ic - IC_START].w    = 0;
                code_img[ic - IC_START].flag = 'A';
                ic++;
                continue;
            }

            if (d->nops == 2) {
                src_mode = inst_parse_mode(li.arg1, &src_reg, &src_imm, src_lbl);
                dst_mode = inst_parse_mode(li.arg2, &dst_reg, &dst_imm, dst_lbl);

                if (src_mode < 0) {
                    char msg[128];
                    sprintf(msg, "invalid source operand: %s", li.arg1);
                    err_print(linenum, msg);
                    pass_errors++;
                    inst_ok = 0;
                } else if (!d->sv[src_mode]) {
                    char msg[128];
                    sprintf(msg, "addressing mode %d not allowed for source of %s",
                            src_mode, d->nm);
                    err_print(linenum, msg);
                    pass_errors++;
                    inst_ok = 0;
                }

                if (dst_mode < 0) {
                    char msg[128];
                    sprintf(msg, "invalid destination operand: %s", li.arg2);
                    err_print(linenum, msg);
                    pass_errors++;
                    inst_ok = 0;
                } else if (!d->dv[dst_mode]) {
                    char msg[128];
                    sprintf(msg, "addressing mode %d not allowed for destination of %s",
                            dst_mode, d->nm);
                    err_print(linenum, msg);
                    pass_errors++;
                    inst_ok = 0;
                }
            } else if (d->nops == 1) {
                dst_mode = inst_parse_mode(li.arg1, &dst_reg, &dst_imm, dst_lbl);
                src_mode = 0;

                if (dst_mode < 0) {
                    char msg[128];
                    sprintf(msg, "invalid operand: %s", li.arg1);
                    err_print(linenum, msg);
                    pass_errors++;
                    inst_ok = 0;
                } else if (!d->dv[dst_mode]) {
                    char msg[128];
                    sprintf(msg, "addressing mode %d not allowed for %s",
                            dst_mode, d->nm);
                    err_print(linenum, msg);
                    pass_errors++;
                    inst_ok = 0;
                }
            }

            if (!inst_ok) {
                code_img[ic - IC_START].w    = 0;
                code_img[ic - IC_START].flag = 'A';
                ic++;
                continue;
            }

            nwords = inst_num_words(idx, src_mode, dst_mode);

            {
                int fw_src = (d->nops == 2) ? src_mode : 0;
                int fw_dst = (d->nops >= 1) ? dst_mode : 0;
                code_img[ic - IC_START].w    = inst_encode_first(idx, fw_src, fw_dst);
                code_img[ic - IC_START].flag = 'A';
            }

            if (d->nops == 2) {
                int sw_idx = ic - IC_START + 1;
                if (src_mode == MODE_IMM) {
                    code_img[sw_idx].w    = (unsigned short)(src_imm & 0xFFF);
                    code_img[sw_idx].flag = 'A';
                } else if (src_mode == MODE_REG) {
                    code_img[sw_idx].w    = (unsigned short)(1 << src_reg);
                    code_img[sw_idx].flag = 'A';
                } else {
                    code_img[sw_idx].w    = 0;
                    code_img[sw_idx].flag = 'A';
                }
                if (dst_mode == MODE_IMM) {
                    code_img[sw_idx + 1].w    = (unsigned short)(dst_imm & 0xFFF);
                    code_img[sw_idx + 1].flag = 'A';
                } else if (dst_mode == MODE_REG) {
                    code_img[sw_idx + 1].w    = (unsigned short)(1 << dst_reg);
                    code_img[sw_idx + 1].flag = 'A';
                } else {
                    code_img[sw_idx + 1].w    = 0;
                    code_img[sw_idx + 1].flag = 'A';
                }
            } else if (d->nops == 1) {
                int sw_idx = ic - IC_START + 1;
                if (dst_mode == MODE_IMM) {
                    code_img[sw_idx].w    = (unsigned short)(dst_imm & 0xFFF);
                    code_img[sw_idx].flag = 'A';
                } else if (dst_mode == MODE_REG) {
                    code_img[sw_idx].w    = (unsigned short)(1 << dst_reg);
                    code_img[sw_idx].flag = 'A';
                } else {
                    code_img[sw_idx].w    = 0;
                    code_img[sw_idx].flag = 'A';
                }
            }

            {
                InstRecord *rec = &inst_recs[inst_rec_count++];
                rec->ic       = ic;
                rec->len      = nwords;
                rec->src_mode = src_mode;
                rec->dst_mode = dst_mode;
                rec->src_reg  = src_reg;
                rec->dst_reg  = dst_reg;
                rec->src_imm  = src_imm;
                rec->dst_imm  = dst_imm;
                strncpy(rec->src_lbl, src_lbl, MAX_ARG - 1);
                rec->src_lbl[MAX_ARG - 1] = '\0';
                strncpy(rec->dst_lbl, dst_lbl, MAX_ARG - 1);
                rec->dst_lbl[MAX_ARG - 1] = '\0';
                rec->inst_idx = idx;
                rec->linenum  = linenum;
            }

            ic += nwords;
        }
    }

    fclose(f);

    *icf_out = ic;
    *dcf_out = dc;
    return pass_errors;
}
