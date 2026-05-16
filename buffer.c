#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include <assert.h>
#include "buffer.h"

#define INITIAL_ROWS 128
#define TABS_INIT    16
#define UNDO_STACK_SIZE 256
#define TAB_SIZE 4

static int default_tab_size = TAB_SIZE;

EditorBuffer *bufferCreate(void) {
    EditorBuffer *buf = (EditorBuffer *)calloc(1, sizeof(EditorBuffer));
    buf->capacity = INITIAL_ROWS;
    buf->rows = (EditorRow *)calloc(buf->capacity, sizeof(EditorRow));
    buf->count = 0;
    buf->dirty = 0;
    buf->filename = NULL;
    buf->tab_size = default_tab_size;
    buf->undo_stack = (UndoState *)calloc(UNDO_STACK_SIZE, sizeof(UndoState));
    buf->num_undo = 0;
    if (buf->count == 0) {
        bufferInsertRow(buf, 0, "", 0);
    }
    bufferPushUndo(buf, 0, 0, 0);
    return buf;
}

void bufferFree(EditorBuffer *buf) {
    if (!buf) return;
    for (int i = 0; i < buf->count; i++) {
        free(buf->rows[i].chars);
        free(buf->rows[i].render);
        free(buf->rows[i].hl);
        free(buf->rows[i].tabs);
    }
    free(buf->rows);
    free(buf->filename);
    for (int i = 0; i < buf->num_undo; i++) {
        UndoState *us = &buf->undo_stack[i];
        for (int j = 0; j < us->row_count; j++) {
            free(us->rows[j].chars);
            free(us->rows[j].render);
            free(us->rows[j].hl);
            free(us->rows[j].tabs);
        }
        free(us->rows);
        free(us->msg);
    }
    free(buf->undo_stack);
    free(buf);
}

int bufferInsertRow(EditorBuffer *buf, int at, const char *s, size_t len) {
    if (at < 0 || at > buf->count) return -1;
    if (buf->count >= buf->capacity) {
        buf->capacity *= 2;
        buf->rows = (EditorRow *)realloc(buf->rows,
                                          buf->capacity * sizeof(EditorRow));
    }
    memmove(&buf->rows[at + 1], &buf->rows[at],
            (buf->count - at) * sizeof(EditorRow));
    buf->count++;
    EditorRow *row = &buf->rows[at];
    memset(row, 0, sizeof(EditorRow));
    if (len && s) {
        row->size = (int)len;
        row->chars = (char *)malloc((size_t)len + 1);
        memcpy(row->chars, s, len);
        row->chars[len] = '\0';
    } else {
        row->size = 0;
        row->chars = (char *)malloc(1);
        row->chars[0] = '\0';
    }
    row->render = NULL;
    row->rsize = 0;
    row->hl = NULL;
    row->idx = at;
    row->tabs = NULL;
    row->tab_count = 0;
    row->tab_cap = 0;
    bufferUpdateRow(buf, row);
    buf->dirty = 1;
    return at;
}

void bufferDeleteRow(EditorBuffer *buf, int at) {
    if (at < 0 || at >= buf->count) return;
    EditorRow *row = &buf->rows[at];
    free(row->chars);
    free(row->render);
    free(row->hl);
    free(row->tabs);
    memmove(&buf->rows[at], &buf->rows[at + 1],
            (buf->count - at - 1) * sizeof(EditorRow));
    buf->count--;
    for (int i = at; i < buf->count; i++) {
        buf->rows[i].idx = i;
    }
    buf->dirty = 1;
}

int bufferRowInsertChar(EditorBuffer *buf, EditorRow *row, int at, int c) {
    if (at < 0 || at > row->size) at = row->size;
    row->chars = (char *)realloc(row->chars, (size_t)row->size + 2);
    memmove(&row->chars[at + 1], &row->chars[at],
            (size_t)(row->size - at) + 1);
    row->size++;
    row->chars[at] = (char)c;
    row->chars[row->size] = '\0';
    bufferUpdateRow(buf, row);
    buf->dirty = 1;
    return 0;
}

void bufferRowDeleteChar(EditorBuffer *buf, EditorRow *row, int at) {
    if (at < 0 || at >= row->size) return;
    memmove(&row->chars[at], &row->chars[at + 1],
            (size_t)(row->size - at));
    row->size--;
    row->chars = (char *)realloc(row->chars, (size_t)row->size + 1);
    row->chars[row->size] = '\0';
    bufferUpdateRow(buf, row);
    buf->dirty = 1;
}

int bufferRowAppendString(EditorBuffer *buf, EditorRow *row,
                           const char *s, size_t len) {
    row->chars = (char *)realloc(row->chars,
                                  (size_t)row->size + len + 1);
    memcpy(&row->chars[row->size], s, len);
    row->size += (int)len;
    row->chars[row->size] = '\0';
    bufferUpdateRow(buf, row);
    buf->dirty = 1;
    return 0;
}

void bufferRowDelRange(EditorBuffer *buf, EditorRow *row, int from, int to) {
    int len = to - from;
    memmove(&row->chars[from], &row->chars[to],
            (size_t)(row->size - to) + 1);
    row->size -= len;
    row->chars = (char *)realloc(row->chars, (size_t)row->size + 1);
    bufferUpdateRow(buf, row);
    buf->dirty = 1;
}

static void tabsFree(EditorRow *row) {
    free(row->tabs);
    row->tabs = NULL;
    row->tab_count = 0;
    row->tab_cap = 0;
}

static void tabsAdd(EditorRow *row, size_t idx, int len) {
    if (row->tab_count >= row->tab_cap) {
        row->tab_cap = row->tab_cap == 0 ? TABS_INIT : row->tab_cap * 2;
        row->tabs = (TabStop *)realloc(row->tabs,
                                        (size_t)row->tab_cap * sizeof(TabStop));
    }
    row->tabs[row->tab_count].idx = idx;
    row->tabs[row->tab_count].len = len;
    row->tab_count++;
}

void bufferUpdateRow(EditorBuffer *buf, EditorRow *row) {
    int tabs_count = 0;
    for (int j = 0; j < row->size; j++) {
        if (row->chars[j] == '\t') tabs_count++;
    }
    free(row->render);
    row->render = (char *)malloc((size_t)row->size + (size_t)tabs_count * ((size_t)buf->tab_size - 1) + 1);
    tabsFree(row);
    int idx = 0;
    for (int j = 0; j < row->size; j++) {
        if (row->chars[j] == '\t') {
            int spaces = buf->tab_size - (idx % buf->tab_size);
            tabsAdd(row, idx, spaces);
            for (int k = 0; k < spaces; k++) row->render[idx++] = ' ';
        } else {
            row->render[idx++] = row->chars[j];
        }
    }
    row->render[idx] = '\0';
    row->rsize = idx;
    free(row->hl);
    row->hl = (unsigned char *)malloc((size_t)row->rsize);
    memset(row->hl, HL_NORMAL, (size_t)row->rsize);
}

int bufferRowCxToRx(EditorRow *row, int cx) {
    int rx = 0;
    for (int j = 0; j < cx; j++) {
        if (j < row->size && row->chars[j] == '\t')
            rx += row->tabs ? row->tabs[0].len : 4;
        else
            rx++;
    }
    return rx;
}

int bufferRowRxToCx(EditorRow *row, int rx) {
    int cur_rx = 0;
    int cx;
    for (cx = 0; cx < row->size; cx++) {
        if (row->chars[cx] == '\t') {
            int sp = row->tabs ? row->tabs[0].len : 4;
            if (cur_rx + sp > rx) return cx;
            cur_rx += sp;
        } else {
            if (cur_rx == rx) return cx;
            cur_rx++;
        }
    }
    return cx;
}

char *bufferRowsToString(EditorBuffer *buf, int *buflen) {
    int totlen = 0;
    for (int i = 0; i < buf->count; i++) {
        totlen += buf->rows[i].size + 1;
    }
    *buflen = totlen > 0 ? totlen - 1 : 0;
    char *buf_data = (char *)malloc((size_t)totlen + 1);
    char *p = buf_data;
    for (int i = 0; i < buf->count; i++) {
        memcpy(p, buf->rows[i].chars, (size_t)buf->rows[i].size);
        p += buf->rows[i].size;
        if (i < buf->count - 1) *p++ = '\n';
    }
    *p = '\0';
    return buf_data;
}

static void undoStateFree(UndoState *us) {
    for (int j = 0; j < us->row_count; j++) {
        free(us->rows[j].chars);
        free(us->rows[j].render);
        free(us->rows[j].hl);
        free(us->rows[j].tabs);
    }
    free(us->rows);
    free(us->msg);
}

static UndoState undoStateCapture(EditorBuffer *buf, int action_type, int cx, int cy) {
    UndoState us;
    us.row_count = buf->count;
    us.rows = (EditorRow *)calloc((size_t)buf->count, sizeof(EditorRow));
    us.last_cx = cx;
    us.last_cy = cy;
    us.last_action = action_type;
    us.msg = NULL;
    us.msg_prefix = 0;
    us.saved_msgs = 0;
    for (int i = 0; i < buf->count; i++) {
        EditorRow *src = &buf->rows[i];
        EditorRow *dst = &us.rows[i];
        dst->size = src->size;
        dst->chars = (char *)malloc((size_t)src->size + 1);
        memcpy(dst->chars, src->chars, (size_t)src->size + 1);
        dst->rsize = src->rsize;
        dst->render = (char *)malloc((size_t)src->rsize + 1);
        memcpy(dst->render, src->render, (size_t)src->rsize + 1);
        dst->hl = (unsigned char *)malloc((size_t)src->rsize);
        memcpy(dst->hl, src->hl, (size_t)src->rsize);
        dst->hl_open_comment = src->hl_open_comment;
        dst->idx = src->idx;
        dst->tab_count = src->tab_count;
        dst->tab_cap = src->tab_cap;
        if (src->tab_count > 0) {
            dst->tabs = (TabStop *)malloc(
                (size_t)src->tab_cap * sizeof(TabStop));
            memcpy(dst->tabs, src->tabs,
                   (size_t)src->tab_cap * sizeof(TabStop));
        } else {
            dst->tabs = NULL;
        }
    }
    return us;
}

static void undoStateRestore(EditorBuffer *buf, UndoState *us) {
    for (int i = 0; i < buf->count; i++) {
        free(buf->rows[i].chars);
        free(buf->rows[i].render);
        free(buf->rows[i].hl);
        free(buf->rows[i].tabs);
    }
    free(buf->rows);
    buf->count = us->row_count;
    buf->capacity = us->row_count > 0 ? us->row_count : INITIAL_ROWS;
    buf->rows = (EditorRow *)calloc((size_t)buf->capacity, sizeof(EditorRow));
    for (int i = 0; i < us->row_count; i++) {
        EditorRow *src = &us->rows[i];
        EditorRow *dst = &buf->rows[i];
        dst->size = src->size;
        dst->chars = (char *)malloc((size_t)src->size + 1);
        memcpy(dst->chars, src->chars, (size_t)src->size + 1);
        dst->rsize = src->rsize;
        dst->render = (char *)malloc((size_t)src->rsize + 1);
        memcpy(dst->render, src->render, (size_t)src->rsize + 1);
        dst->hl = (unsigned char *)malloc((size_t)src->rsize);
        memcpy(dst->hl, src->hl, (size_t)src->rsize);
        dst->hl_open_comment = src->hl_open_comment;
        dst->idx = i;
        dst->tab_count = src->tab_count;
        dst->tab_cap = src->tab_cap;
        if (src->tab_count > 0) {
            dst->tabs = (TabStop *)malloc((size_t)src->tab_cap * sizeof(TabStop));
            memcpy(dst->tabs, src->tabs,
                   (size_t)src->tab_cap * sizeof(TabStop));
        } else {
            dst->tabs = NULL;
        }
    }
}

void bufferPushUndo(EditorBuffer *buf, int action_type, int cx, int cy) {
    for (int i = buf->num_undo; i < UNDO_STACK_SIZE; i++) {
        undoStateFree(&buf->undo_stack[i]);
    }
    if (buf->num_undo >= UNDO_STACK_SIZE) {
        undoStateFree(&buf->undo_stack[0]);
        memmove(buf->undo_stack, buf->undo_stack + 1,
                (UNDO_STACK_SIZE - 1) * sizeof(UndoState));
        buf->num_undo = UNDO_STACK_SIZE - 1;
    }
    buf->undo_stack[buf->num_undo] = undoStateCapture(buf, action_type, cx, cy);
    buf->num_undo++;
}

void bufferUndo(EditorBuffer *buf, int *cx, int *cy) {
    if (buf->num_undo <= 1) return;
    buf->num_undo--;
    UndoState *us = &buf->undo_stack[buf->num_undo - 1];
    undoStateRestore(buf, us);
    *cx = us->last_cx;
    *cy = us->last_cy;
}

void bufferRedo(EditorBuffer *buf, int *cx, int *cy) {
    if (buf->num_undo >= UNDO_STACK_SIZE) return;
    UndoState *us = &buf->undo_stack[buf->num_undo];
    if (us->row_count == 0) return;
    buf->num_undo++;
    undoStateRestore(buf, us);
    *cx = us->last_cx;
    *cy = us->last_cy;
}
