#ifndef FILEIO_H
#define FILEIO_H

#include "buffer.h"
#include "display.h"
#include "syntax.h"

void fileOpen(EditorBuffer *buf, EditorDisplay *d, SyntaxRegistry *reg,
              const char *filename);
void fileSave(EditorBuffer *buf, EditorDisplay *d);
void fileSaveAs(EditorBuffer *buf, EditorDisplay *d, const char *filename);

#endif
