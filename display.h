#ifndef DISPLAY_H
#define DISPLAY_H

#include "buffer.h"

typedef struct {
    int rowoff;
    int coloff;
    int cx;
    int cy;
    int rx;
    int mode;
    char statusmsg[256];
    time_t statusmsg_time;
    int search_hit;
    int search_dir;
    int show_line_numbers;
    int wrap_lines;
} EditorDisplay;

void displayInit(EditorDisplay *d);
void displayRefresh(EditorDisplay *d, EditorBuffer *buf, struct EditorSyntax *syn);
void displaySetStatusMessage(EditorDisplay *d, const char *fmt, ...);

#endif
