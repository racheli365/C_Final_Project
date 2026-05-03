/* line_parser.c - splits source lines into label/op/args */
#include "line_parser.h"
#include <string.h>
#include <ctype.h>

static void lp_trim(char *s)
{
    int len;
    char *p = s;
    while (*p && isspace((unsigned char)*p)) p++;
    memmove(s, p, strlen(p) + 1);
    len = (int)strlen(s);
    while (len > 0 && isspace((unsigned char)s[len - 1]))
        s[--len] = '\0';
}

int lp_is_empty(const char *line)
{
    while (*line) {
        if (!isspace((unsigned char)*line)) return 0;
        line++;
    }
    return 1;
}

int lp_is_comment(const char *line)
{
    while (*line && isspace((unsigned char)*line)) line++;
    return *line == ';';
}

void lp_split(const char *line, LineInfo *out)
{
    char buf[256];
    char *p;
    char *rest;
    int   len;

    memset(out, 0, sizeof(*out));
    strncpy(buf, line, 255);
    buf[255] = '\0';

    p = buf;
    while (*p && isspace((unsigned char)*p)) p++;

    /* check for label: first token ends with ':' with no spaces before it */
    rest = p;
    while (*rest && !isspace((unsigned char)*rest) && *rest != ':') rest++;
    if (*rest == ':') {
        len = (int)(rest - p);
        if (len > 0 && len < 32) {
            strncpy(out->label, p, len);
            out->label[len] = '\0';
            out->has_label  = 1;
        }
        p = rest + 1;
        while (*p && isspace((unsigned char)*p)) p++;
    }

    /* operation */
    rest = p;
    while (*rest && !isspace((unsigned char)*rest)) rest++;
    len = (int)(rest - p);
    if (len > 0 && len < 16) {
        strncpy(out->operation, p, len);
        out->operation[len] = '\0';
    }
    p = rest;
    while (*p && isspace((unsigned char)*p)) p++;

    if (*p == '\0') {
        out->arg_count = 0;
        return;
    }

    /* operands: split on comma */
    rest = strchr(p, ',');
    if (rest == NULL) {
        /* one argument */
        strncpy(out->arg1, p, 63);
        out->arg1[63] = '\0';
        lp_trim(out->arg1);
        out->arg_count = 1;
    } else {
        len = (int)(rest - p);
        if (len >= 64) len = 63;
        strncpy(out->arg1, p, len);
        out->arg1[len] = '\0';
        lp_trim(out->arg1);

        p = rest + 1;
        strncpy(out->arg2, p, 63);
        out->arg2[63] = '\0';
        lp_trim(out->arg2);
        out->arg_count = 2;
    }
}
