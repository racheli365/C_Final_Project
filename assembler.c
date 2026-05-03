/* assembler.c - top-level coordinator for the two-pass assembler */
#include "assembler.h"
#include "asm_internal.h"
#include "common.h"
#include "error.h"
#include "symbol.h"
#include "emit.h"
#include "macro.h"
#include "pass1.h"
#include "pass2.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

int asm_process(const char *basename)
{
    char *src_path;
    char *am_path;
    char *ob_path;
    char *ent_path;
    char *ext_path;
    int   blen;
    int   macro_errors;
    int   p1_errors;
    int   p2_errors;
    int   icf;
    int   dcf;
    int   has_ext;
    SymTable sym;

    blen     = (int)strlen(basename);
    src_path = (char *)malloc(blen + 4);
    am_path  = (char *)malloc(blen + 4);
    ob_path  = (char *)malloc(blen + 4);
    ent_path = (char *)malloc(blen + 5);
    ext_path = (char *)malloc(blen + 5);

    if (!src_path || !am_path || !ob_path || !ent_path || !ext_path) {
        err_print(0, "out of memory");
        free(src_path); free(am_path); free(ob_path); free(ent_path); free(ext_path);
        return 1;
    }

    sprintf(src_path, "%s.as", basename);
    sprintf(am_path,  "%s.am", basename);
    sprintf(ob_path,  "%s.ob", basename);
    sprintf(ent_path, "%s.ent", basename);
    sprintf(ext_path, "%s.ext", basename);

    err_reset();
    macro_errors = mac_expand(src_path, am_path);

    if (macro_errors > 0) {
        free(src_path); free(am_path); free(ob_path); free(ent_path); free(ext_path);
        return 1;
    }

    sym_init(&sym);
    memset(code_img, 0, sizeof(code_img));
    memset(data_img, 0, sizeof(data_img));

    err_reset();
    p1_errors = do_first_pass(am_path, &sym, &icf, &dcf);

    if (p1_errors > 0) {
        free(src_path); free(am_path); free(ob_path); free(ent_path); free(ext_path);
        return 1;
    }

    sym_adjust_data(&sym, icf);

    p2_errors = do_second_pass(am_path, &sym, icf);

    if (p2_errors > 0) {
        free(src_path); free(am_path); free(ob_path); free(ent_path); free(ext_path);
        return 1;
    }

    emit_object(ob_path, code_img, IC_START, icf, data_img, dcf);

    if (emit_has_entries(&sym))
        emit_entries(ent_path, &sym);

    has_ext = ext_ref_count > 0;
    if (has_ext)
        emit_externals(ext_path, ext_refs, ext_ref_count);

    free(src_path);
    free(am_path);
    free(ob_path);
    free(ent_path);
    free(ext_path);
    return 0;
}
