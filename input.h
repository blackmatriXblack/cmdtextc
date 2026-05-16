#ifndef INPUT_H
#define INPUT_H

#include "buffer.h"
#include "display.h"
#include "syntax.h"

typedef enum {
    MODE_NORMAL,
    MODE_INSERT,
    MODE_COMMAND,
    MODE_SEARCH,
    MODE_VISUAL,
    MODE_REPLACE,
} EditorMode;

void inputProcessKeypress(int key, EditorBuffer *buf, EditorDisplay *d,
                          SyntaxRegistry *reg, int *running);
void inputPrompt(EditorDisplay *d, EditorBuffer *buf, const char *prompt,
                 void (*callback)(char *, EditorBuffer *, EditorDisplay *,
                                  SyntaxRegistry *, int *));

#endif
