/* symbol.c - open-addressing hash table for symbols */
#include "symbol.h"
#include <string.h>

static unsigned int sym_hash(const char *s)
{
    unsigned int h = 5381;
    while (*s) {
        h = h * 33 + (unsigned char)(*s);
        s++;
    }
    return h;
}

void sym_init(SymTable *t)
{
    int i;
    t->used = 0;
    for (i = 0; i < SYM_CAPACITY; i++) {
        t->entries[i].id[0] = '\0';
        t->entries[i].loc   = 0;
        t->entries[i].props = 0;
    }
}

int sym_insert(SymTable *t, const char *name, int loc, int props)
{
    unsigned int h;
    int idx;
    int i;

    if (t->used >= SYM_CAPACITY - 1)
        return 0;

    h   = sym_hash(name) % SYM_CAPACITY;
    idx = (int)h;

    for (i = 0; i < SYM_CAPACITY; i++) {
        int slot = (idx + i) % SYM_CAPACITY;
        if (t->entries[slot].id[0] == '\0') {
            strncpy(t->entries[slot].id, name, MAX_LABEL - 1);
            t->entries[slot].id[MAX_LABEL - 1] = '\0';
            t->entries[slot].loc   = loc;
            t->entries[slot].props = props;
            t->used++;
            return 1;
        }
        if (strcmp(t->entries[slot].id, name) == 0)
            return 0;
    }
    return 0;
}

TableEntry *sym_search(SymTable *t, const char *name)
{
    unsigned int h;
    int idx;
    int i;

    h   = sym_hash(name) % SYM_CAPACITY;
    idx = (int)h;

    for (i = 0; i < SYM_CAPACITY; i++) {
        int slot = (idx + i) % SYM_CAPACITY;
        if (t->entries[slot].id[0] == '\0')
            return NULL;
        if (strcmp(t->entries[slot].id, name) == 0)
            return &t->entries[slot];
    }
    return NULL;
}

void sym_add_prop(SymTable *t, const char *name, int prop)
{
    TableEntry *e = sym_search(t, name);
    if (e)
        e->props |= prop;
}

void sym_adjust_data(SymTable *t, int icf)
{
    int i;
    for (i = 0; i < SYM_CAPACITY; i++) {
        if (t->entries[i].id[0] != '\0' &&
            (t->entries[i].props & PROP_DATA) &&
            !(t->entries[i].props & PROP_EXTERN)) {
            t->entries[i].loc += icf;
        }
    }
}
