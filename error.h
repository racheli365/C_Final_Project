/* error.h - centralized error reporting interface */
#ifndef ERROR_H
#define ERROR_H

void err_print(int line, const char *msg);
int  err_count(void);
void err_reset(void);

#endif
