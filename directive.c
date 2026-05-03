/* directive.c - .data/.string/.entry/.extern handling */
#include "directive.h"
#include "error.h"
#include <string.h>
#include <ctype.h>
#include <stdlib.h>

static void d_trim(char *s)
{
    int len;
    char *p = s;
    while (*p && isspace((unsigned char)*p)) p++;
    memmove(s, p, strlen(p) + 1);
    len = (int)strlen(s);
    while (len > 0 && isspace((unsigned char)s[len - 1]))
        s[--len] = '\0';
}

static int d_is_valid_int(const char *s)
{
    int i = 0;
    if (s[i] == '+' || s[i] == '-') i++;
    if (!isdigit((unsigned char)s[i])) return 0;
    for (; s[i]; i++) {
        if (!isdigit((unsigned char)s[i])) return 0;
    }
    return 1;
}

int dir_handle_data(const char *args, BinWord *data_img, int *dc, int linenum)
{
    char buf[256];
    char token[64];
    char *p;
    char *start;
    int   errors = 0;
    int   found  = 0;
    int   expect_num = 1;

    strncpy(buf, args, 255);
    buf[255] = '\0';
    d_trim(buf);

    if (buf[0] == '\0') {
        err_print(linenum, ".data requires at least one value");
        return 1;
    }

    p = buf;
    while (*p) {
        while (*p && isspace((unsigned char)*p)) p++;
        if (*p == '\0') break;

        if (*p == ',') {
            if (!found) {
                err_print(linenum, ".data: unexpected leading comma");
                errors++;
            } else if (expect_num) {
                err_print(linenum, ".data: consecutive commas");
                errors++;
            }
            expect_num = 1;
            p++;
            continue;
        }

        /* read token */
        start = p;
        {
            int ti = 0;
            while (*p && !isspace((unsigned char)*p) && *p != ',') {
                if (ti < 63) token[ti++] = *p;
                p++;
            }
            token[ti] = '\0';
        }

        if (!expect_num && found) {
            err_print(linenum, ".data: missing comma between values");
            errors++;
        }

        if (!d_is_valid_int(token)) {
            char msg[128];
            sprintf(msg, ".data: invalid number '%s'", token);
            err_print(linenum, msg);
            errors++;
        } else {
            int val = atoi(token);
            if (*dc < MAX_MEMORY) {
                data_img[*dc].w    = (unsigned short)(val & 0xFFF);
                data_img[*dc].flag = 'A';
                (*dc)++;
            }
        }
        found     = 1;
        expect_num = 0;
        (void)start;
    }

    if (expect_num && found) {
        err_print(linenum, ".data: trailing comma");
        errors++;
    }

    return errors;
}

int dir_handle_string(const char *args, BinWord *data_img, int *dc, int linenum)
{
    char buf[256];
    char *p;
    char *end;

    strncpy(buf, args, 255);
    buf[255] = '\0';
    d_trim(buf);

    if (buf[0] != '"') {
        err_print(linenum, ".string: missing opening quote");
        return 1;
    }

    p = buf + 1;
    end = strrchr(p, '"');
    if (!end || end == p - 1) {
        err_print(linenum, ".string: missing closing quote");
        return 1;
    }

    /* store characters up to closing quote */
    while (p < end) {
        if (*dc < MAX_MEMORY) {
            data_img[*dc].w    = (unsigned short)((unsigned char)*p);
            data_img[*dc].flag = 'A';
            (*dc)++;
        }
        p++;
    }
    /* null terminator */
    if (*dc < MAX_MEMORY) {
        data_img[*dc].w    = 0;
        data_img[*dc].flag = 'A';
        (*dc)++;
    }
    return 0;
}

int dir_handle_extern(const char *args, SymTable *sym, int linenum)
{
    char name[MAX_LABEL];
    char buf[256];
    char *p;
    int   i;
    TableEntry *existing;

    strncpy(buf, args, 255);
    buf[255] = '\0';
    d_trim(buf);

    /* get the label name */
    p = buf;
    i = 0;
    while (*p && !isspace((unsigned char)*p) && i < MAX_LABEL - 1)
        name[i++] = *p++;
    name[i] = '\0';

    if (name[0] == '\0') {
        err_print(linenum, ".extern: missing label name");
        return 1;
    }

    existing = sym_search(sym, name);
    if (existing) {
        if (existing->props & PROP_EXTERN) {
            return 0; /* duplicate extern is OK */
        }
        err_print(linenum, ".extern: symbol already defined as non-external");
        return 1;
    }

    sym_insert(sym, name, 0, PROP_EXTERN);
    return 0;
}

int dir_handle_entry(const char *args, SymTable *sym, int linenum)
{
    char name[MAX_LABEL];
    char buf[256];
    char *p;
    int   i;
    TableEntry *existing;

    strncpy(buf, args, 255);
    buf[255] = '\0';
    d_trim(buf);

    p = buf;
    i = 0;
    while (*p && !isspace((unsigned char)*p) && i < MAX_LABEL - 1)
        name[i++] = *p++;
    name[i] = '\0';

    if (name[0] == '\0') {
        err_print(linenum, ".entry: missing label name");
        return 1;
    }

    existing = sym_search(sym, name);
    if (existing) {
        if (existing->props & PROP_EXTERN) {
            err_print(linenum, ".entry: symbol is already declared extern");
            return 1;
        }
        existing->props |= PROP_ENTRY;
        return 0;
    }

    /* not found yet -- mark as entry, will be checked after pass1 */
    sym_insert(sym, name, 0, PROP_ENTRY);
    return 0;
}
