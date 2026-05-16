#ifndef BUFFER_H
#define BUFFER_H

#include <stddef.h>

#define HL_HIGHLIGHT_NUMBERS (1<<0)
#define HL_HIGHLIGHT_STRINGS (1<<1)

typedef enum {
    HL_NORMAL = 0,
    HL_COMMENT,
    HL_MLCOMMENT,
    HL_KEYWORD1,
    HL_KEYWORD2,
    HL_STRING,
    HL_NUMBER,
    HL_MATCH,
    HL_SEARCH_MATCH,
    HL_ERROR,
    HL_PREPROC,
    HL_TYPE,
    HL_FUNCTION,
    HL_CONSTANT,
    HL_OPERATOR,
} HlColor;

typedef struct {
    size_t idx;
    int    len;
} TabStop;

typedef struct {
    int    size;
    char   *chars;
    char   *render;
    int    rsize;
    unsigned char *hl;
    int    hl_open_comment;
    int    idx;
    TabStop *tabs;
    int    tab_count;
    int    tab_cap;
} EditorRow;

typedef struct {
    int last_cx;
    int last_cy;
    int last_action;
    EditorRow *rows;
    int row_count;
    int row_cap;
    char *msg;
    char msg_prefix;
    long long saved_msgs;
} UndoState;

typedef struct {
    EditorRow *rows;
    int count;
    int capacity;
    int dirty;
    char *filename;
    int    num_undo;
    UndoState *undo_stack;
    int    tab_size;
} EditorBuffer;

EditorBuffer *bufferCreate(void);
void bufferFree(EditorBuffer *buf);
int  bufferInsertRow(EditorBuffer *buf, int at, const char *s, size_t len);
void bufferDeleteRow(EditorBuffer *buf, int at);
int  bufferRowInsertChar(EditorBuffer *buf, EditorRow *row, int at, int c);
void bufferRowDeleteChar(EditorBuffer *buf, EditorRow *row, int at);
int  bufferRowAppendString(EditorBuffer *buf, EditorRow *row, const char *s, size_t len);
void bufferRowDelRange(EditorBuffer *buf, EditorRow *row, int from, int to);
char *bufferRowsToString(EditorBuffer *buf, int *buflen);
void bufferUpdateRow(EditorBuffer *buf, EditorRow *row);
int  bufferRowCxToRx(EditorRow *row, int cx);
int  bufferRowRxToCx(EditorRow *row, int rx);
void bufferPushUndo(EditorBuffer *buf, int action_type, int cx, int cy);
void bufferUndo(EditorBuffer *buf, int *cx, int *cy);
void bufferRedo(EditorBuffer *buf, int *cx, int *cy);

#endif
