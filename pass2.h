/* pass2.h - second pass interface */
#ifndef PASS2_H
#define PASS2_H

#include "symbol.h"

int do_second_pass(const char *am_path, SymTable *sym, int icf);

#endif
