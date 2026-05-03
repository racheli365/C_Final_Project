/* macro.c - macro expansion preprocessor */
#include "macro.h"
#include "error.h"
#include "instruction.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

#define MAX_MACRO_NAME 32
#define MAX_MACRO_BODY 4096
#define MAX_MACROS     64

typedef struct {
    char name[MAX_MACRO_NAME];
    char body[MAX_MACRO_BODY];
} MacroDef;

static MacroDef macros[MAX_MACROS];
static int      macro_count = 0;

static void trim_line(char *s)
{
    int len;
    char *p = s;
    while (*p && isspace((unsigned char)*p)) p++;
    memmove(s, p, strlen(p) + 1);
    len = (int)strlen(s);
    while (len > 0 && isspace((unsigned char)s[len - 1]))
        s[--len] = '\0';
}

static int find_macro(const char *name)
{
    int i;
    for (i = 0; i < macro_count; i++) {
        if (strcmp(macros[i].name, name) == 0)
            return i;
    }
    return -1;
}

static int is_valid_macro_name(const char *name)
{
    if (!isalpha((unsigned char)name[0])) return 0;
    if (inst_is_reserved(name)) return 0;
    /* check directive names */
    if (strcmp(name, "data") == 0 || strcmp(name, "string") == 0 ||
        strcmp(name, "entry") == 0 || strcmp(name, "extern") == 0)
        return 0;
    if (strcmp(name, "mcro") == 0 || strcmp(name, "mcroend") == 0)
        return 0;
    return 1;
}

int mac_expand(const char *src_path, const char *am_path)
{
    FILE *fin;
    FILE *fout;
    char  line[256];
    char  token[MAX_MACRO_NAME];
    char  trimmed[256];
    int   in_macro    = 0;
    int   cur_macro   = -1;
    int   linenum     = 0;
    int   errors      = 0;
    char  cur_name[MAX_MACRO_NAME];
    char *p;
    int   idx;

    macro_count = 0;

    fin = fopen(src_path, "r");
    if (!fin) {
        err_print(0, "cannot open source file");
        return 1;
    }

    fout = fopen(am_path, "w");
    if (!fout) {
        fclose(fin);
        err_print(0, "cannot create .am file");
        return 1;
    }

    while (fgets(line, sizeof(line), fin)) {
        linenum++;

        /* copy and trim for token detection */
        strncpy(trimmed, line, 255);
        trimmed[255] = '\0';
        /* remove newline from end for trim */
        {
            int tlen = (int)strlen(trimmed);
            if (tlen > 0 && trimmed[tlen - 1] == '\n')
                trimmed[tlen - 1] = '\0';
        }
        trim_line(trimmed);

        /* get first token */
        p = trimmed;
        {
            int ti = 0;
            while (*p && !isspace((unsigned char)*p) && ti < MAX_MACRO_NAME - 1)
                token[ti++] = *p++;
            token[ti] = '\0';
        }

        if (in_macro) {
            if (strcmp(token, "mcroend") == 0) {
                /* check nothing after mcroend */
                in_macro = 0;
                cur_macro = -1;
            } else {
                /* append line to macro body */
                if (cur_macro >= 0) {
                    int blen = (int)strlen(macros[cur_macro].body);
                    int llen = (int)strlen(line);
                    if (blen + llen < MAX_MACRO_BODY - 1) {
                        strcat(macros[cur_macro].body, line);
                    }
                }
            }
            continue;
        }

        if (strcmp(token, "mcro") == 0) {
            /* get macro name */
            while (*p && isspace((unsigned char)*p)) p++;
            {
                int ni = 0;
                while (*p && !isspace((unsigned char)*p) && ni < MAX_MACRO_NAME - 1)
                    cur_name[ni++] = *p++;
                cur_name[ni] = '\0';
            }

            if (!is_valid_macro_name(cur_name)) {
                char msg[128];
                sprintf(msg, "invalid macro name: %s", cur_name);
                err_print(linenum, msg);
                errors++;
                in_macro = 1;
                cur_macro = -1;
                continue;
            }

            if (macro_count >= MAX_MACROS) {
                err_print(linenum, "too many macros");
                errors++;
                in_macro = 1;
                cur_macro = -1;
                continue;
            }

            cur_macro = macro_count++;
            strncpy(macros[cur_macro].name, cur_name, MAX_MACRO_NAME - 1);
            macros[cur_macro].name[MAX_MACRO_NAME - 1] = '\0';
            macros[cur_macro].body[0] = '\0';
            in_macro = 1;
            continue;
        }

        /* check if line is a macro call */
        idx = find_macro(token);
        if (idx >= 0 && trimmed[strlen(token)] == '\0') {
            /* expand macro */
            fputs(macros[idx].body, fout);
            continue;
        }

        /* normal line: write to .am */
        fputs(line, fout);
    }

    fclose(fin);
    fclose(fout);

    return errors;
}
