#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <stdio.h>
#include <stdarg.h>
#include "input.h"
#include "fileio.h"
#include "terminal.h"

#define MODE_NORMAL 0
#define MODE_INSERT 1
#define MODE_COMMAND 2
#define MODE_SEARCH 3
#define MODE_VISUAL 4
#define MODE_REPLACE 5

static int search_match_count = 0;

static void bufferUndoSafe(EditorBuffer *buf, EditorDisplay *d) {
    int cx = d->cx, cy = d->cy;
    bufferUndo(buf, &cx, &cy);
    if (cy >= buf->count) cy = buf->count - 1;
    if (cy < 0) cy = 0;
    if (cx > buf->rows[cy].size) cx = buf->rows[cy].size;
    d->cx = cx; d->cy = cy;
    d->rx = bufferRowCxToRx(&buf->rows[cy], cx);
}

static void scrollToCursor(EditorDisplay *d, EditorBuffer *buf) {
    ScreenSize ss = termGetScreenSize();
    int rows = ss.rows - 2;
    if (d->cy < d->rowoff) d->rowoff = d->cy;
    if (d->cy >= d->rowoff + rows) d->rowoff = d->cy - rows + 1;
    if (d->cy < buf->count && d->rx < d->coloff) d->coloff = d->rx;
    int lnw = 6;
    if (d->cy < buf->count && d->rx >= d->coloff + ss.cols - lnw)
        d->coloff = d->rx - ss.cols + lnw + 1;
    if (d->coloff < 0) d->coloff = 0;
}

static void searchCallback(char *query, EditorBuffer *buf, EditorDisplay *d,
                           SyntaxRegistry *reg, int *running) {
    if (!query || strlen(query) == 0) {
        d->search_hit = -1;
        return;
    }
    if (buf->count == 0) {
        d->search_hit = -1;
        return;
    }

    static char last_query[256] = "";
    int new_search = strcmp(query, last_query) != 0;
    if (new_search) {
        strcpy(last_query, query);
        search_match_count = 0;
    }

    int start_y = d->cy;
    int dir = d->search_dir;
    int found = 0;

    for (int k = 0; k < buf->count; k++) {
        int i = (start_y + k * dir + buf->count) % buf->count;
        EditorRow *row = &buf->rows[i];
        char *p = strstr(row->render, query);
        if (p) {
            int match_x = (int)(p - row->render);
            if (d->search_hit != match_x || d->cy != i) {
                d->cy = i;
                d->cx = bufferRowRxToCx(row, match_x);
                d->rx = match_x;
                d->search_hit = match_x;
                d->search_dir = dir;
                search_match_count++;
                found = 1;

                for (int j = 0; j < row->rsize; j++) {
                    row->hl[j] = HL_NORMAL;
                }
                memset(&row->hl[match_x], HL_SEARCH_MATCH,
                       (size_t)strlen(query));
                break;
            }
        }
    }

    if (found) {
        displaySetStatusMessage(d, "Match %d: \"%s\"", search_match_count, query);
    } else {
        displaySetStatusMessage(d, "Pattern not found: \"%s\"", query);
    }
}

void inputProcessKeypress(int key, EditorBuffer *buf, EditorDisplay *d,
                          SyntaxRegistry *reg, int *running) {
    switch (d->mode) {
        case MODE_NORMAL:
            switch (key) {
                case 'h': case ARROW_LEFT:
                    if (d->cx > 0) { d->cx--; }
                    else if (d->cy > 0) {
                        d->cy--;
                        d->cx = buf->rows[d->cy].size;
                    }
                    break;
                case 'j': case ARROW_DOWN:
                    if (d->cy < buf->count - 1) {
                        d->cy++;
                        if (d->cx > buf->rows[d->cy].size)
                            d->cx = buf->rows[d->cy].size;
                    }
                    break;
                case 'k': case ARROW_UP:
                    if (d->cy > 0) {
                        d->cy--;
                        if (d->cx > buf->rows[d->cy].size)
                            d->cx = buf->rows[d->cy].size;
                    }
                    break;
                case 'l': case ARROW_RIGHT:
                    if (d->cy < buf->count && d->cx < buf->rows[d->cy].size)
                        d->cx++;
                    else if (d->cy < buf->count - 1 && d->cx == buf->rows[d->cy].size) {
                        d->cy++;
                        d->cx = 0;
                    }
                    break;

                case 'i':
                    d->mode = MODE_INSERT;
                    displaySetStatusMessage(d, " -- INSERT --");
                    break;

                case 'a':
                    if (d->cy < buf->count && d->cx < buf->rows[d->cy].size)
                        d->cx++;
                    d->mode = MODE_INSERT;
                    displaySetStatusMessage(d, " -- INSERT --");
                    break;

                case 'I':
                    d->cx = 0;
                    d->mode = MODE_INSERT;
                    displaySetStatusMessage(d, " -- INSERT --");
                    break;

                case 'A':
                    if (d->cy < buf->count)
                        d->cx = buf->rows[d->cy].size;
                    d->mode = MODE_INSERT;
                    displaySetStatusMessage(d, " -- INSERT --");
                    break;

                case 'o':
                    bufferInsertRow(buf, d->cy + 1, "", 0);
                    bufferPushUndo(buf, 0, d->cx, d->cy);
                    d->cy++;
                    d->cx = 0;
                    d->mode = MODE_INSERT;
                    displaySetStatusMessage(d, " -- INSERT --");
                    break;

                case 'O':
                    bufferInsertRow(buf, d->cy, "", 0);
                    bufferPushUndo(buf, 0, d->cx, d->cy);
                    d->cx = 0;
                    d->mode = MODE_INSERT;
                    displaySetStatusMessage(d, " -- INSERT --");
                    break;

                case 'x':
                    if (d->cy < buf->count) {
                        if (d->cx < buf->rows[d->cy].size) {
                            bufferRowDeleteChar(buf, &buf->rows[d->cy], d->cx);
                        } else if (d->cy < buf->count - 1) {
                            if (buf->rows[d->cy + 1].size > 0)
                                bufferRowAppendString(buf, &buf->rows[d->cy],
                                    buf->rows[d->cy + 1].chars,
                                    buf->rows[d->cy + 1].size);
                            bufferDeleteRow(buf, d->cy + 1);
                        }
                        bufferPushUndo(buf, 0, d->cx, d->cy);
                    }
                    break;

                case DEL_KEY:
                    if (d->cy < buf->count && d->cx > 0) {
                        bufferRowDeleteChar(buf, &buf->rows[d->cy], d->cx - 1);
                        d->cx--;
                        bufferPushUndo(buf, 0, d->cx, d->cy);
                    }
                    break;

                case 'd':
                    if (d->cy < buf->count) {
                        if (d->cx < buf->rows[d->cy].size) {
                            bufferRowDelRange(buf, &buf->rows[d->cy], d->cx, d->cx + 1);
                            bufferPushUndo(buf, 0, d->cx, d->cy);
                        }
                    }
                    break;

                case 'w':
                    while (d->cy < buf->count && d->cx < buf->rows[d->cy].size &&
                           !isspace((unsigned char)buf->rows[d->cy].chars[d->cx]))
                        d->cx++;
                    while (d->cy < buf->count && d->cx < buf->rows[d->cy].size &&
                           isspace((unsigned char)buf->rows[d->cy].chars[d->cx]))
                        d->cx++;
                    if (d->cy < buf->count && d->cx >= buf->rows[d->cy].size) {
                        d->cy++;
                        d->cx = 0;
                    }
                    break;

                case 'b':
                    d->cx--;
                    while (d->cx > 0 && isspace((unsigned char)buf->rows[d->cy].chars[d->cx]))
                        d->cx--;
                    while (d->cx > 0 && !isspace((unsigned char)buf->rows[d->cy].chars[d->cx - 1]))
                        d->cx--;
                    break;

                case '0': case HOME_KEY:
                    d->cx = 0;
                    break;
                case '$': case END_KEY:
                    if (d->cy < buf->count)
                        d->cx = buf->rows[d->cy].size;
                    break;

                case 'g':
                    {
                        int k2 = termReadKey();
                        if (k2 == 'g') {
                            d->cy = 0;
                            d->cx = 0;
                        }
                    }
                    break;

                case 'G':
                    d->cy = buf->count - 1;
                    if (d->cy < 0) d->cy = 0;
                    d->cx = buf->rows[d->cy].size;
                    break;

                case 'u':
                    bufferUndoSafe(buf, d);
                    break;

                case CTRL_KEY('r'):
                    bufferRedo(buf, &d->cx, &d->cy);
                    break;

                case 'v':
                    d->mode = MODE_VISUAL;
                    displaySetStatusMessage(d, " -- VISUAL --");
                    break;

                case '/':
                    d->mode = MODE_SEARCH;
                    d->search_dir = 1;
                    d->search_hit = -1;
                    displaySetStatusMessage(d, "/");
                    break;

                case '?':
                    d->mode = MODE_SEARCH;
                    d->search_dir = -1;
                    d->search_hit = -1;
                    displaySetStatusMessage(d, "?");
                    break;

                case 'n':
                    if (d->search_hit >= 0) {
                        d->cy = (d->cy + d->search_dir + buf->count) % buf->count;
                        displayRefresh(d, buf, reg->current);
                    }
                    break;

                case 'N':
                    if (d->search_hit >= 0) {
                        d->cy = (d->cy - d->search_dir + buf->count) % buf->count;
                        displayRefresh(d, buf, reg->current);
                    }
                    break;

                case ':':
                    d->mode = MODE_COMMAND;
                    displaySetStatusMessage(d, ":");
                    break;

                case CTRL_KEY('s'):
                    fileSave(buf, d);
                    break;

                case PAGE_UP:
                    {
                        ScreenSize ss = termGetScreenSize();
                        int rows = ss.rows - 2;
                        d->cy -= rows;
                        if (d->cy < 0) d->cy = 0;
                        if (d->cx > buf->rows[d->cy].size)
                            d->cx = buf->rows[d->cy].size;
                    }
                    break;

                case PAGE_DOWN:
                    {
                        ScreenSize ss = termGetScreenSize();
                        int rows = ss.rows - 2;
                        d->cy += rows;
                        if (d->cy >= buf->count) d->cy = buf->count - 1;
                        if (d->cx > buf->rows[d->cy].size)
                            d->cx = buf->rows[d->cy].size;
                    }
                    break;
            }
            break;

        case MODE_INSERT:
            switch (key) {
                case ESC:
                    bufferPushUndo(buf, 1, d->cx, d->cy);
                    d->mode = MODE_NORMAL;
                    if (d->cx > 0) d->cx--;
                    displaySetStatusMessage(d, "");
                    break;

                case ENTER:
                    {
                        EditorRow *row = &buf->rows[d->cy];
                        bufferInsertRow(buf, d->cy + 1,
                            &row->chars[d->cx], (size_t)(row->size - d->cx));
                        row->size = d->cx;
                        row->chars = (char *)realloc(row->chars, (size_t)d->cx + 1);
                        row->chars[d->cx] = '\0';
                        bufferUpdateRow(buf, row);
                        if (d->cy + 1 < buf->count)
                            bufferUpdateRow(buf, &buf->rows[d->cy + 1]);
                        d->cy++;
                        d->cx = 0;
                    }
                    break;

                case BACKSPACE:
                    if (d->cy < buf->count && d->cx > 0) {
                        bufferRowDeleteChar(buf, &buf->rows[d->cy], d->cx - 1);
                        d->cx--;
                    } else if (d->cy > 0) {
                        d->cx = buf->rows[d->cy - 1].size;
                        if (buf->rows[d->cy].size > 0)
                            bufferRowAppendString(buf, &buf->rows[d->cy - 1],
                                buf->rows[d->cy].chars, buf->rows[d->cy].size);
                        bufferDeleteRow(buf, d->cy);
                        d->cy--;
                    }
                    break;

                case DEL_KEY:
                    if (d->cy < buf->count && d->cx < buf->rows[d->cy].size) {
                        bufferRowDeleteChar(buf, &buf->rows[d->cy], d->cx);
                    } else if (d->cy < buf->count - 1) {
                        EditorRow *row = &buf->rows[d->cy];
                        EditorRow *next = &buf->rows[d->cy + 1];
                        if (next->size > 0)
                            bufferRowAppendString(buf, row, next->chars, next->size);
                        bufferDeleteRow(buf, d->cy + 1);
                    }
                    break;

                case ARROW_LEFT:
                    if (d->cx > 0) d->cx--;
                    else if (d->cy > 0) {
                        d->cy--;
                        d->cx = buf->rows[d->cy].size;
                    }
                    break;
                case ARROW_RIGHT:
                    if (d->cy < buf->count && d->cx < buf->rows[d->cy].size)
                        d->cx++;
                    else if (d->cy < buf->count - 1 && d->cx == buf->rows[d->cy].size) {
                        d->cy++;
                        d->cx = 0;
                    }
                    break;
                case ARROW_UP:
                    if (d->cy > 0) d->cy--;
                    if (d->cx > buf->rows[d->cy].size) d->cx = buf->rows[d->cy].size;
                    break;
                case ARROW_DOWN:
                    if (d->cy < buf->count - 1) d->cy++;
                    if (d->cx > buf->rows[d->cy].size) d->cx = buf->rows[d->cy].size;
                    break;

                case HOME_KEY: d->cx = 0; break;
                case END_KEY:
                    if (d->cy < buf->count) d->cx = buf->rows[d->cy].size;
                    break;

                case PAGE_UP:
                case PAGE_DOWN:
                    {
                        ScreenSize ss = termGetScreenSize();
                        int r = ss.rows - 2;
                        if (key == PAGE_UP) d->cy -= r;
                        else d->cy += r;
                        if (d->cy < 0) d->cy = 0;
                        if (d->cy >= buf->count) d->cy = buf->count - 1;
                        if (d->cx > buf->rows[d->cy].size)
                            d->cx = buf->rows[d->cy].size;
                    }
                    break;

                case CTRL_KEY('s'):
                    fileSave(buf, d);
                    break;

                default:
                    if (key >= 32 && key <= 126) {
                        if (d->cy < buf->count) {
                            bufferRowInsertChar(buf, &buf->rows[d->cy], d->cx, key);
                            d->cx++;
                        }
                    }
                    break;
            }
            break;

        case MODE_COMMAND:
            {
                static char query[256] = "";
                static int qlen = 0;
                if (key == ':' && d->statusmsg[0] == ':') {
                    qlen = 0;
                    query[0] = '\0';
                    break;
                }
                if (key == ENTER) {
                    if (strcmp(query, "w") == 0) {
                        fileSave(buf, d);
                    } else if (strcmp(query, "q") == 0) {
                        if (buf->dirty) {
                            displaySetStatusMessage(d, "Unsaved changes! Use :q! to force quit.");
                        } else {
                            *running = 0;
                        }
                    } else if (strcmp(query, "wq") == 0 || strcmp(query, "x") == 0) {
                        fileSave(buf, d);
                        if (!buf->dirty) *running = 0;
                    } else if (strcmp(query, "q!") == 0) {
                        *running = 0;
                    } else if (strncmp(query, "e ", 2) == 0) {
                        fileOpen(buf, d, reg, query + 2);
                    } else if (strcmp(query, "set nu") == 0) {
                        d->show_line_numbers = 1;
                        displaySetStatusMessage(d, "Line numbers enabled");
                    } else if (strcmp(query, "set nonu") == 0) {
                        d->show_line_numbers = 0;
                        displaySetStatusMessage(d, "Line numbers disabled");
                    } else if (strcmp(query, "set ts=2") == 0) {
                        buf->tab_size = 2;
                        for (int i = 0; i < buf->count; i++)
                            bufferUpdateRow(buf, &buf->rows[i]);
                    } else if (strcmp(query, "set ts=4") == 0) {
                        buf->tab_size = 4;
                        for (int i = 0; i < buf->count; i++)
                            bufferUpdateRow(buf, &buf->rows[i]);
                    } else if (strcmp(query, "set ts=8") == 0) {
                        buf->tab_size = 8;
                        for (int i = 0; i < buf->count; i++)
                            bufferUpdateRow(buf, &buf->rows[i]);
                    } else if (strncmp(query, "w ", 2) == 0) {
                        fileSaveAs(buf, d, query + 2);
                    } else {
                        displaySetStatusMessage(d, "Unknown command: %s", query);
                    }
                    d->mode = MODE_NORMAL;
                    qlen = 0;
                    query[0] = '\0';
                } else if (key == ESC || key == CTRL_KEY('c')) {
                    d->mode = MODE_NORMAL;
                    qlen = 0;
                    query[0] = '\0';
                } else if (key == BACKSPACE) {
                    if (qlen > 0) {
                        qlen--;
                        query[qlen] = '\0';
                        char sb[300];
                        snprintf(sb, sizeof(sb), ":%s", query);
                        displaySetStatusMessage(d, "%s", sb);
                    }
                } else if (key >= 32 && key <= 126 && qlen < 250) {
                    query[qlen++] = (char)key;
                    query[qlen] = '\0';
                    char sb[300];
                    snprintf(sb, sizeof(sb), ":%s", query);
                    displaySetStatusMessage(d, "%s", sb);
                }
            }
            break;

        case MODE_SEARCH:
            {
                static char query[256] = "";
                static int qlen = 0;
                if (key == '/' || key == '?') {
                    qlen = 0;
                    query[0] = '\0';
                    if (key == '/') d->search_dir = 1;
                    else d->search_dir = -1;
                    break;
                }
                if (key == ENTER) {
                    searchCallback(query, buf, d, reg, running);
                    d->mode = MODE_NORMAL;
                    qlen = 0;
                    query[0] = '\0';
                } else if (key == ESC || key == CTRL_KEY('c')) {
                    d->mode = MODE_NORMAL;
                    qlen = 0;
                    query[0] = '\0';
                } else if (key == BACKSPACE) {
                    if (qlen > 0) {
                        qlen--;
                        query[qlen] = '\0';
                        char sb[300];
                        snprintf(sb, sizeof(sb), "%c%s",
                                 d->search_dir == 1 ? '/' : '?', query);
                        displaySetStatusMessage(d, "%s", sb);
                    }
                } else if (key >= 32 && key <= 126 && qlen < 250) {
                    query[qlen++] = (char)key;
                    query[qlen] = '\0';
                    char sb[300];
                    snprintf(sb, sizeof(sb), "%c%s",
                             d->search_dir == 1 ? '/' : '?', query);
                    displaySetStatusMessage(d, "%s", sb);
                }
            }
            break;

        case MODE_VISUAL:
            if (key == ESC) {
                d->mode = MODE_NORMAL;
                displaySetStatusMessage(d, "");
            } else if (key == 'y') {
                d->mode = MODE_NORMAL;
                displaySetStatusMessage(d, "Copied selection (clipboard not supported)");
            }
            break;
    }

    if (d->cy >= buf->count) d->cy = buf->count - 1;
    if (d->cy < 0) d->cy = 0;
    if (d->cy < buf->count) {
        if (d->cx > buf->rows[d->cy].size) d->cx = buf->rows[d->cy].size;
        d->rx = bufferRowCxToRx(&buf->rows[d->cy], d->cx);
    }
    scrollToCursor(d, buf);

    if (d->mode == MODE_INSERT || d->mode == MODE_REPLACE) {
        displaySetStatusMessage(d, " -- %s --",
            d->mode == MODE_INSERT ? "INSERT" : "REPLACE");
    }
}
