/* directive.h - directive handling interface */
#ifndef DIRECTIVE_H
#define DIRECTIVE_H

#include "common.h"
#include "symbol.h"

int dir_handle_data(const char *args, BinWord *data_img, int *dc, int linenum);
int dir_handle_string(const char *args, BinWord *data_img, int *dc, int linenum);
int dir_handle_extern(const char *args, SymTable *sym, int linenum);
int dir_handle_entry(const char *args, SymTable *sym, int linenum);

#endif
