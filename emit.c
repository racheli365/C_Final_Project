/* emit.c - output file writing */
#include "emit.h"
#include <stdio.h>
#include <string.h>

void emit_object(const char *path, BinWord *code, int ic_start, int icf,
                 BinWord *data, int dcf)
{
    FILE *f;
    int   i;
    int   inst_count = icf - ic_start;
    int   addr;

    f = fopen(path, "w");
    if (!f) return;

    fprintf(f, "%d %d\n", inst_count, dcf);

    addr = ic_start;
    for (i = 0; i < inst_count; i++) {
        fprintf(f, "%04d %03X %c\n", addr, code[i].w & 0xFFF, code[i].flag);
        addr++;
    }

    for (i = 0; i < dcf; i++) {
        fprintf(f, "%04d %03X %c\n", addr, data[i].w & 0xFFF, data[i].flag);
        addr++;
    }

    fclose(f);
}

void emit_entries(const char *path, SymTable *sym)
{
    FILE *f;
    int   i;

    f = fopen(path, "w");
    if (!f) return;

    for (i = 0; i < SYM_CAPACITY; i++) {
        if (sym->entries[i].id[0] != '\0' &&
            (sym->entries[i].props & PROP_ENTRY) &&
            !(sym->entries[i].props & PROP_EXTERN)) {
            fprintf(f, "%s %04d\n", sym->entries[i].id, sym->entries[i].loc);
        }
    }

    fclose(f);
}

void emit_externals(const char *path, ExtRef *refs, int count)
{
    FILE *f;
    int   i;

    f = fopen(path, "w");
    if (!f) return;

    for (i = 0; i < count; i++) {
        fprintf(f, "%s %04d\n", refs[i].name, refs[i].addr);
    }

    fclose(f);
}

int emit_has_entries(SymTable *sym)
{
    int i;
    for (i = 0; i < SYM_CAPACITY; i++) {
        if (sym->entries[i].id[0] != '\0' &&
            (sym->entries[i].props & PROP_ENTRY) &&
            !(sym->entries[i].props & PROP_EXTERN))
            return 1;
    }
    return 0;
}
