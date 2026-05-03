/* symbol.h - symbol table interface */
#ifndef SYMBOL_H
#define SYMBOL_H

#include "common.h"

#define SYM_CAPACITY 512

typedef struct {
    TableEntry entries[SYM_CAPACITY];
    int        used;
} SymTable;

void sym_init(SymTable *t);
int  sym_insert(SymTable *t, const char *name, int loc, int props);
TableEntry *sym_search(SymTable *t, const char *name);
void sym_add_prop(SymTable *t, const char *name, int prop);
void sym_adjust_data(SymTable *t, int icf);

#endif
