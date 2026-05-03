/* line_parser.h - source line parsing interface */
#ifndef LINE_PARSER_H
#define LINE_PARSER_H

typedef struct {
    char label[32];
    char operation[16];
    char arg1[64];
    char arg2[64];
    int  has_label;
    int  arg_count;
} LineInfo;

void lp_split(const char *line, LineInfo *out);
int  lp_is_empty(const char *line);
int  lp_is_comment(const char *line);

#endif
