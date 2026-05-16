#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <signal.h>
#include <windows.h>
#include "buffer.h"
#include "display.h"
#include "input.h"
#include "fileio.h"
#include "syntax.h"
#include "terminal.h"

static void cleanup(void) {
    termDisableAltBuf();
    termShowCursor();
    termRestore();
}

static BOOL WINAPI ctrlHandler(DWORD fdwCtrlType) {
    (void)fdwCtrlType;
    cleanup();
    exit(0);
    return TRUE;
}

static void printUsage(const char *prog) {
    fprintf(stderr,
        "CmdTextC Text Editor v1.0\n"
        "Usage: %s [filename]\n"
        "Keybindings (vim-like):\n"
        "  i     Enter Insert mode\n"
        "  ESC   Return to Normal mode\n"
        "  :w    Save file\n"
        "  :q    Quit\n"
        "  :wq   Save and quit\n"
        "  :q!   Force quit\n"
        "  :e file  Open file\n"
        "  /text    Search forward\n"
        "  ?text    Search backward\n"
        "  gg    Go to top\n"
        "  G     Go to bottom\n"
        "  u     Undo\n"
        "  Ctrl+r  Redo\n"
        "  Ctrl+s  Save\n",
        prog);
}

int main(int argc, char **argv) {
    SetConsoleCtrlHandler(ctrlHandler, TRUE);
    atexit(cleanup);

    EditorBuffer *buf = bufferCreate();
    EditorDisplay d;
    displayInit(&d);
    SyntaxRegistry *reg = syntaxInit();

    termInit();
    termEnableAltBuf();

    if (argc >= 2) {
        fileOpen(buf, &d, reg, argv[1]);
    }

    d.mode = MODE_NORMAL;
    displaySetStatusMessage(&d, "HELP: i=insert  :w=save  :q=quit  /=search  ESC=normal");

    int running = 1;
    while (running) {
        displayRefresh(&d, buf, reg->current);
        int key = termReadKey();
        inputProcessKeypress(key, buf, &d, reg, &running);
    }

    termClearScreen();
    termDisableAltBuf();
    termShowCursor();
    termRestore();

    syntaxFree(reg);
    bufferFree(buf);

    return 0;
}
