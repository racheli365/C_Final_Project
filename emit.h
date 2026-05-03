/* emit.h - output file generation interface */
#ifndef EMIT_H
#define EMIT_H

#include "common.h"
#include "symbol.h"

typedef struct {
    char name[MAX_LABEL];
    int  addr;
} ExtRef;

void emit_object(const char *path, BinWord *code, int ic_start, int icf,
                 BinWord *data, int dcf);
void emit_entries(const char *path, SymTable *sym);
void emit_externals(const char *path, ExtRef *refs, int count);
int  emit_has_entries(SymTable *sym);

#endif
