#include <windows.h>
#include <conio.h>
#include "terminal.h"

static HANDLE hStdout;
static HANDLE hStdin;
static DWORD origConsoleModeIn;
static DWORD origConsoleModeOut;
static BOOL origAltBuf = FALSE;

void termInit(void) {
    hStdout = GetStdHandle(STD_OUTPUT_HANDLE);
    hStdin  = GetStdHandle(STD_INPUT_HANDLE);

    GetConsoleMode(hStdin, &origConsoleModeIn);
    GetConsoleMode(hStdout, &origConsoleModeOut);

    DWORD inMode = origConsoleModeIn;
    inMode &= ~(ENABLE_LINE_INPUT | ENABLE_ECHO_INPUT);
    inMode &= ~(ENABLE_PROCESSED_INPUT);
    inMode |= ENABLE_VIRTUAL_TERMINAL_INPUT;
    inMode |= ENABLE_WINDOW_INPUT;
    SetConsoleMode(hStdin, inMode);

    DWORD outMode = origConsoleModeOut | ENABLE_VIRTUAL_TERMINAL_PROCESSING;
    outMode |= DISABLE_NEWLINE_AUTO_RETURN;
    SetConsoleMode(hStdout, outMode);
}

void termRestore(void) {
    termDisableAltBuf();
    termShowCursor();
    SetConsoleMode(hStdin, origConsoleModeIn);
    SetConsoleMode(hStdout, origConsoleModeOut);
}

ScreenSize termGetScreenSize(void) {
    CONSOLE_SCREEN_BUFFER_INFO csbi;
    ScreenSize size = {24, 80};
    if (GetConsoleScreenBufferInfo(hStdout, &csbi)) {
        size.cols = csbi.srWindow.Right - csbi.srWindow.Left + 1;
        size.rows = csbi.srWindow.Bottom - csbi.srWindow.Top + 1;
    }
    return size;
}

void termGetCursorPos(int *row, int *col) {
    CONSOLE_SCREEN_BUFFER_INFO csbi;
    if (GetConsoleScreenBufferInfo(hStdout, &csbi)) {
        *row = csbi.dwCursorPosition.Y;
        *col = csbi.dwCursorPosition.X;
    }
}

void termSetCursorPos(int row, int col) {
    COORD coord = {(SHORT)col, (SHORT)row};
    SetConsoleCursorPosition(hStdout, coord);
}

void termWrite(const char *s, int len) {
    DWORD written;
    WriteConsoleA(hStdout, s, (DWORD)len, &written, NULL);
}

void termEnableAltBuf(void) {
    origAltBuf = TRUE;
    termWrite("\x1b[?1049h", 8);
}

void termDisableAltBuf(void) {
    if (origAltBuf) {
        termWrite("\x1b[?1049l", 8);
        origAltBuf = FALSE;
    }
}

void termHideCursor(void) {
    termWrite("\x1b[?25l", 6);
}

void termShowCursor(void) {
    termWrite("\x1b[?25h", 6);
}

void termClearScreen(void) {
    termWrite("\x1b[2J", 4);
    termWrite("\x1b[H", 3);
}

int termGetch(void) {
    return _getch();
}

int termReadKey(void) {
    int c = _getch();
    if (c == 224 || c == 0) {
        int c2 = _getch();
        switch (c2) {
            case 72: return ARROW_UP;
            case 80: return ARROW_DOWN;
            case 75: return ARROW_LEFT;
            case 77: return ARROW_RIGHT;
            case 71: return HOME_KEY;
            case 79: return END_KEY;
            case 73: return PAGE_UP;
            case 81: return PAGE_DOWN;
            case 83: return DEL_KEY;
            case 59: return F1_KEY;
            case 60: return F2_KEY;
            case 61: return F3_KEY;
            case 62: return F4_KEY;
            case 63: return F5_KEY;
            case 64: return F6_KEY;
            case 65: return F7_KEY;
            case 66: return F8_KEY;
            case 67: return F9_KEY;
            case 68: return F10_KEY;
            case 133: return F11_KEY;
            case 134: return F12_KEY;
        }
    }
    return c;
}
