/* pass1.h - first pass interface */
#ifndef PASS1_H
#define PASS1_H

#include "symbol.h"

int do_first_pass(const char *am_path, SymTable *sym, int *icf_out, int *dcf_out);

#endif
