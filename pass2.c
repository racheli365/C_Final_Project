/* pass2.c - second pass: symbol resolution and .entry processing */
#include "pass2.h"
#include "asm_internal.h"
#include "common.h"
#include "error.h"
#include "line_parser.h"
#include "instruction.h"
#include "symbol.h"
#include <stdio.h>
#include <string.h>
#include <ctype.h>

int do_second_pass(const char *am_path, SymTable *sym, int icf)
{
    FILE    *f;
    char     line[256];
    int      linenum = 0;
    int      pass_errors = 0;
    int      rec_idx = 0;
    LineInfo li;

    ext_ref_count = 0;

    f = fopen(am_path, "r");
    if (!f) {
        err_print(0, "cannot open .am file for pass 2");
        return 1;
    }

    while (fgets(line, sizeof(line), f)) {
        linenum++;

        if (lp_is_empty(line) || lp_is_comment(line)) continue;

        lp_split(line, &li);

        if (li.operation[0] == '\0') continue;

        /* handle .entry */
        if (strcmp(li.operation, ".entry") == 0) {
            char args[256];
            char name[MAX_LABEL];
            char *p;
            int   i;
            TableEntry *e;

            if (li.arg_count >= 1) {
                strncpy(args, li.arg1, 255);
                args[255] = '\0';
            } else {
                args[0] = '\0';
            }

            p = args;
            while (*p && isspace((unsigned char)*p)) p++;
            i = 0;
            while (*p && !isspace((unsigned char)*p) && i < MAX_LABEL - 1)
                name[i++] = *p++;
            name[i] = '\0';

            if (name[0] == '\0') {
                err_print(linenum, ".entry: missing label");
                pass_errors++;
                continue;
            }

            e = sym_search(sym, name);
            if (!e) {
                char msg[128];
                sprintf(msg, ".entry: undefined symbol %s", name);
                err_print(linenum, msg);
                pass_errors++;
            } else if (e->props & PROP_EXTERN) {
                err_print(linenum, ".entry: symbol is extern");
                pass_errors++;
            } else {
                e->props |= PROP_ENTRY;
            }
            continue;
        }

        /* skip directives */
        if (strcmp(li.operation, ".data") == 0 ||
            strcmp(li.operation, ".string") == 0 ||
            strcmp(li.operation, ".extern") == 0)
            continue;

        /* skip unknown operations (already reported in pass1) */
        if (inst_lookup(li.operation) < 0) continue;

        /* process instruction record */
        if (rec_idx >= inst_rec_count) continue;
        {
            InstRecord *rec = &inst_recs[rec_idx++];
            InstDef    *d   = inst_get(rec->inst_idx);
            int         ci  = rec->ic - IC_START;

            if (d->nops == 2) {
                int sw = ci + 1;
                int dw = ci + 2;

                if (rec->src_mode == MODE_DIR) {
                    TableEntry *e = sym_search(sym, rec->src_lbl);
                    if (!e) {
                        char msg[128];
                        sprintf(msg, "undefined symbol: %s", rec->src_lbl);
                        err_print(rec->linenum, msg);
                        pass_errors++;
                    } else if (e->props & PROP_EXTERN) {
                        code_img[sw].w    = 0;
                        code_img[sw].flag = 'E';
                        if (ext_ref_count < MAX_EXT_REFS) {
                            strncpy(ext_refs[ext_ref_count].name, rec->src_lbl, MAX_LABEL-1);
                            ext_refs[ext_ref_count].addr = rec->ic + 1;
                            ext_ref_count++;
                        }
                    } else {
                        code_img[sw].w    = (unsigned short)(e->loc & 0xFFF);
                        code_img[sw].flag = 'R';
                    }
                } else if (rec->src_mode == MODE_REL) {
                    TableEntry *e = sym_search(sym, rec->src_lbl);
                    if (!e) {
                        char msg[128];
                        sprintf(msg, "undefined symbol: %s", rec->src_lbl);
                        err_print(rec->linenum, msg);
                        pass_errors++;
                    } else {
                        int dist = e->loc - (rec->ic + 1);
                        code_img[sw].w    = (unsigned short)(dist & 0xFFF);
                        code_img[sw].flag = 'A';
                    }
                }

                if (rec->dst_mode == MODE_DIR) {
                    TableEntry *e = sym_search(sym, rec->dst_lbl);
                    if (!e) {
                        char msg[128];
                        sprintf(msg, "undefined symbol: %s", rec->dst_lbl);
                        err_print(rec->linenum, msg);
                        pass_errors++;
                    } else if (e->props & PROP_EXTERN) {
                        code_img[dw].w    = 0;
                        code_img[dw].flag = 'E';
                        if (ext_ref_count < MAX_EXT_REFS) {
                            strncpy(ext_refs[ext_ref_count].name, rec->dst_lbl, MAX_LABEL-1);
                            ext_refs[ext_ref_count].addr = rec->ic + 2;
                            ext_ref_count++;
                        }
                    } else {
                        code_img[dw].w    = (unsigned short)(e->loc & 0xFFF);
                        code_img[dw].flag = 'R';
                    }
                } else if (rec->dst_mode == MODE_REL) {
                    TableEntry *e = sym_search(sym, rec->dst_lbl);
                    if (!e) {
                        char msg[128];
                        sprintf(msg, "undefined symbol: %s", rec->dst_lbl);
                        err_print(rec->linenum, msg);
                        pass_errors++;
                    } else {
                        int dist = e->loc - (rec->ic + 2);
                        code_img[dw].w    = (unsigned short)(dist & 0xFFF);
                        code_img[dw].flag = 'A';
                    }
                }
            } else if (d->nops == 1) {
                int dw = ci + 1;

                if (rec->dst_mode == MODE_DIR) {
                    TableEntry *e = sym_search(sym, rec->dst_lbl);
                    if (!e) {
                        char msg[128];
                        sprintf(msg, "undefined symbol: %s", rec->dst_lbl);
                        err_print(rec->linenum, msg);
                        pass_errors++;
                    } else if (e->props & PROP_EXTERN) {
                        code_img[dw].w    = 0;
                        code_img[dw].flag = 'E';
                        if (ext_ref_count < MAX_EXT_REFS) {
                            strncpy(ext_refs[ext_ref_count].name, rec->dst_lbl, MAX_LABEL-1);
                            ext_refs[ext_ref_count].addr = rec->ic + 1;
                            ext_ref_count++;
                        }
                    } else {
                        code_img[dw].w    = (unsigned short)(e->loc & 0xFFF);
                        code_img[dw].flag = 'R';
                    }
                } else if (rec->dst_mode == MODE_REL) {
                    TableEntry *e = sym_search(sym, rec->dst_lbl);
                    if (!e) {
                        char msg[128];
                        sprintf(msg, "undefined symbol: %s", rec->dst_lbl);
                        err_print(rec->linenum, msg);
                        pass_errors++;
                    } else {
                        int dist = e->loc - (rec->ic + 1);
                        code_img[dw].w    = (unsigned short)(dist & 0xFFF);
                        code_img[dw].flag = 'A';
                    }
                }
            }
        }
    }

    fclose(f);

    /* check that all .entry symbols are actually defined */
    {
        int i;
        for (i = 0; i < SYM_CAPACITY; i++) {
            if (sym->entries[i].id[0] != '\0' &&
                (sym->entries[i].props & PROP_ENTRY) &&
                !(sym->entries[i].props & PROP_EXTERN) &&
                !(sym->entries[i].props & PROP_CODE) &&
                !(sym->entries[i].props & PROP_DATA)) {
                char msg[128];
                sprintf(msg, ".entry symbol not defined: %s", sym->entries[i].id);
                err_print(0, msg);
                pass_errors++;
            }
        }
    }

    (void)icf;
    return pass_errors;
}
