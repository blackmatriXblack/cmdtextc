#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include "fileio.h"
#include "buffer.h"

extern void bufferUpdateRow(EditorBuffer *buf, EditorRow *row);

void fileOpen(EditorBuffer *buf, EditorDisplay *d, SyntaxRegistry *reg,
              const char *filename) {
    if (!filename || strlen(filename) == 0) return;

    FILE *fp = fopen(filename, "r");
    if (!fp) {
        displaySetStatusMessage(d, "Cannot open: %s", filename);
        return;
    }

    free(buf->filename);
    buf->filename = _strdup(filename);
    buf->dirty = 0;

    buf->count = 0;

    char chunk[4096];
    char *line = NULL;
    size_t linecap = 0;
    size_t linelen = 0;
    size_t n;

    while ((n = fread(chunk, 1, sizeof(chunk), fp)) > 0) {
        for (size_t i = 0; i < n; i++) {
            if (linelen + 1 >= linecap) {
                linecap = linecap == 0 ? 256 : linecap * 2;
                line = (char *)realloc(line, linecap);
            }
            line[linelen++] = chunk[i];
            if (chunk[i] == '\n' || chunk[i] == '\r') {
                size_t l = linelen;
                while (l > 0 && (line[l - 1] == '\n' || line[l - 1] == '\r'))
                    l--;
                bufferInsertRow(buf, buf->count, line, l);
                linelen = 0;
                if (chunk[i] == '\r' && i + 1 < n && chunk[i + 1] == '\n')
                    i++;
            }
        }
    }
    if (linelen > 0) {
        while (linelen > 0 && (line[linelen - 1] == '\n' || line[linelen - 1] == '\r'))
            linelen--;
        bufferInsertRow(buf, buf->count, line, linelen);
    }
    free(line);
    fclose(fp);

    if (buf->count == 0) {
        bufferInsertRow(buf, 0, "", 0);
    }

    syntaxSelectHighlight(reg, buf);
    d->cx = 0;
    d->cy = 0;
    d->rx = 0;
    d->rowoff = 0;
    d->coloff = 0;
    displaySetStatusMessage(d, "Opened: %s [%d lines, %s]",
        filename, buf->count,
        reg->last_syntax_name ? reg->last_syntax_name : "plain text");
}

void fileSave(EditorBuffer *buf, EditorDisplay *d) {
    if (!buf->filename) {
        displaySetStatusMessage(d, "No filename. Use :w <filename> to save.");
        return;
    }

    char tmpname[1024];
    snprintf(tmpname, sizeof(tmpname), "%s.tmp", buf->filename);

    int len;
    char *data = bufferRowsToString(buf, &len);
    FILE *fp = fopen(tmpname, "w");
    if (!fp) {
        displaySetStatusMessage(d, "Cannot save: %s", strerror(errno));
        free(data);
        return;
    }

    if (len > 0) fwrite(data, (size_t)len, 1, fp);
    fclose(fp);
    free(data);

    if (remove(buf->filename) != 0 && errno != ENOENT) {
        remove(tmpname);
        displaySetStatusMessage(d, "Cannot replace file: %s", strerror(errno));
        return;
    }

    if (rename(tmpname, buf->filename) != 0) {
        displaySetStatusMessage(d, "Cannot rename: %s", strerror(errno));
        return;
    }

    buf->dirty = 0;
    displaySetStatusMessage(d, "Saved %d bytes to %s", len, buf->filename);
}

void fileSaveAs(EditorBuffer *buf, EditorDisplay *d, const char *filename) {
    if (!filename || strlen(filename) == 0) {
        displaySetStatusMessage(d, "No filename specified.");
        return;
    }

    free(buf->filename);
    buf->filename = _strdup(filename);
    fileSave(buf, d);
}
