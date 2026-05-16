#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include <stdarg.h>
#include <ctype.h>
#include <time.h>
#include <math.h>
#include "display.h"
#include "syntax.h"
#include "terminal.h"

#define MSG_TIMEOUT 5

static char screenbuf[1024 * 64];
static int sb_len = 0;

static void sbAppend(const char *s, int len) {
    if (sb_len + len < (int)sizeof(screenbuf)) {
        memcpy(&screenbuf[sb_len], s, (size_t)len);
        sb_len += len;
    }
}

static void sbAppendFmt(const char *fmt, ...) {
    char buf[256];
    va_list ap;
    va_start(ap, fmt);
    int n = vsnprintf(buf, sizeof(buf), fmt, ap);
    va_end(ap);
    if (n > 0) sbAppend(buf, n);
}

static void sbSetColor(HlColor hl) {
    if (hl == HL_NORMAL) {
        sbAppend("\x1b[39m", 5);
        return;
    }
    sbAppendFmt("\x1b[%dm", syntaxToColor(hl));
}

void displayInit(EditorDisplay *d) {
    d->rowoff = 0;
    d->coloff = 0;
    d->cx = 0;
    d->cy = 0;
    d->rx = 0;
    d->mode = 0;
    d->statusmsg[0] = '\0';
    d->statusmsg_time = 0;
    d->search_hit = -1;
    d->search_dir = 1;
    d->show_line_numbers = 1;
    d->wrap_lines = 0;
}

void displaySetStatusMessage(EditorDisplay *d, const char *fmt, ...) {
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(d->statusmsg, sizeof(d->statusmsg), fmt, ap);
    va_end(ap);
    d->statusmsg_time = (int)time(NULL);
}

void displayRefresh(EditorDisplay *d, EditorBuffer *buf, EditorSyntax *current_syn) {
    ScreenSize ss = termGetScreenSize();
    int screenrows = ss.rows;
    int screencols = ss.cols;

    sb_len = 0;
    sbAppend("\x1b[?25l", 6);
    sbAppend("\x1b[H", 3);

    int ln_width = 0;
    if (d->show_line_numbers) {
        int max_num = buf->count;
        while (max_num > 0) { ln_width++; max_num /= 10; }
        if (ln_width < 3) ln_width = 3;
        ln_width += 2;
    }

    int text_cols = screencols - ln_width;
    if (text_cols < 4) text_cols = 4;

    int screen_body_rows = screenrows - 2;

    /* scroll */
    if (d->cy < d->rowoff) d->rowoff = d->cy;
    if (d->cy >= d->rowoff + screen_body_rows) d->rowoff = d->cy - screen_body_rows + 1;
    if (d->rowoff < 0) d->rowoff = 0;

    char *filetype = current_syn ? current_syn->filetype : "no ft";

    for (int i = 0; i < screen_body_rows; i++) {
        int filerow = d->rowoff + i;
        if (filerow >= buf->count) {
            if (buf->count == 0 && i == screen_body_rows / 3) {
                char welcome[128];
                int welcomelen;
                if (buf->filename) {
                    welcomelen = snprintf(welcome, sizeof(welcome),
                        "  CmdTextC Editor -- %s  [%s]", buf->filename, filetype);
                } else {
                    welcomelen = snprintf(welcome, sizeof(welcome),
                        "  CmdTextC Editor -- version 1.0");
                }
                if (welcomelen > screencols) welcomelen = screencols;
                int padding = (screencols - welcomelen) / 2;
                if (padding < 0) padding = 0;
                for (int j = 0; j < padding; j++) sbAppend(" ", 1);
                sbAppend(welcome, welcomelen);
            }
            sbAppend("\x1b[K", 3);
        } else {
            EditorRow *row = &buf->rows[filerow];

            if (d->show_line_numbers) {
                char lnbuf[16];
                int lnpad = ln_width - 2;
                snprintf(lnbuf, sizeof(lnbuf), "%*d ", lnpad, filerow + 1);
                sbSetColor(HL_COMMENT);
                sbAppend(lnbuf, (int)strlen(lnbuf));
                sbSetColor(HL_NORMAL);
            }

            if (row->rsize == 0) {
                sbAppend("\x1b[K", 3);
                sbSetColor(HL_NORMAL);
            } else {
                int coloff = d->coloff;
                int len = row->rsize - coloff;
                if (len < 0) len = 0;
                if (len > text_cols) len = text_cols;

                char *c = &row->render[coloff];
                unsigned char *hl = &row->hl[coloff];
                int current_color = -1;

                for (int j = 0; j < len; j++) {
                    if (iscntrl((unsigned char)c[j])) {
                        char sym = (c[j] <= 26) ? '@' + c[j] : '?';
                        sbSetColor(HL_ERROR);
                        sbAppend("\x1b[7m", 4);
                        sbAppend(&sym, 1);
                        sbAppend("\x1b[27m", 5);
                        current_color = -1;
                    } else if (hl[j] == HL_NORMAL) {
                        if (current_color != HL_NORMAL) {
                            sbSetColor(HL_NORMAL);
                            current_color = HL_NORMAL;
                        }
                        sbAppend(&c[j], 1);
                    } else {
                        int color = hl[j];
                        if (color != current_color) {
                            sbSetColor((HlColor)color);
                            current_color = color;
                        }
                        sbAppend(&c[j], 1);
                    }
                }
                sbAppend("\x1b[K", 3);
                sbSetColor(HL_NORMAL);
            }
        }
        sbAppend("\r\n", 2);
    }

    /* status bar */
    sbAppend("\x1b[7m", 4);
    char status[256];
    char modestr[16];
    switch (d->mode) {
        case 0: strcpy(modestr, "NORMAL"); break;
        case 1: strcpy(modestr, "INSERT"); break;
        case 2: strcpy(modestr, "COMMAND"); break;
        case 3: strcpy(modestr, "SEARCH"); break;
        case 4: strcpy(modestr, "VISUAL"); break;
        case 5: strcpy(modestr, "REPLACE"); break;
        default: strcpy(modestr, "???"); break;
    }

    int slen = snprintf(status, sizeof(status),
        " %.20s%s -- %s | %d lines | %d,%d | %s%s ",
        buf->filename ? buf->filename : "[No Name]",
        buf->dirty ? " [+]" : "",
        modestr, buf->count, d->cy + 1, d->cx + 1,
        filetype,
        buf->dirty ? " (modified)" : "");

    if (slen > screencols) slen = screencols;
    sbAppend(status, slen);
    while (slen < screencols) {
        sbAppend(" ", 1);
        slen++;
    }
    sbAppend("\x1b[27m", 5);
    sbAppend("\r\n", 2);

    /* message bar */
    sbAppend("\x1b[K", 3);
    if (time(NULL) - d->statusmsg_time < MSG_TIMEOUT) {
        sbAppend(d->statusmsg, (int)strlen(d->statusmsg));
    }

    /* cursor position */
    int cursor_y = (d->cy - d->rowoff);
    if (cursor_y >= screen_body_rows) cursor_y = screen_body_rows - 1;
    if (cursor_y < 0) cursor_y = 0;

    int cursor_x = d->rx - d->coloff + ln_width;
    if (cursor_x < ln_width) cursor_x = ln_width;
    if (cursor_x >= screencols) cursor_x = screencols - 1;

    sbAppendFmt("\x1b[%d;%dH", cursor_y + 1, cursor_x + 1);
    sbAppend("\x1b[?25h", 6);

    termWrite(screenbuf, sb_len);
}
