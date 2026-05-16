#ifndef SYNTAX_H
#define SYNTAX_H

#include "buffer.h"

typedef struct EditorSyntax {
    char *filetype;
    char **filematch;
    char **keywords;
    char *singleline_comment_start;
    char *multiline_comment_start;
    char *multiline_comment_end;
    int flags;
    int keyword_count;
    int filematch_count;
} EditorSyntax;

typedef struct {
    EditorSyntax *syntaxes;
    int count;
    int capacity;
    char *last_syntax_name;
    EditorSyntax *current;
} SyntaxRegistry;

SyntaxRegistry *syntaxInit(void);
void syntaxFree(SyntaxRegistry *reg);
void syntaxSelectHighlight(SyntaxRegistry *reg, EditorBuffer *buf);
void syntaxUpdateHighlight(SyntaxRegistry *reg, EditorRow *row);
int  syntaxToColor(HlColor hl);

#endif
