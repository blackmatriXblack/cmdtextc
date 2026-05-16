#ifndef TERMINAL_H
#define TERMINAL_H

#define CTRL_KEY(k) ((k) & 0x1f)

enum editorKey {
    BACKSPACE = 8,
    ENTER = 13,
    ESC = 27,
    ARROW_LEFT = 1000,
    ARROW_RIGHT,
    ARROW_UP,
    ARROW_DOWN,
    HOME_KEY,
    END_KEY,
    PAGE_UP,
    PAGE_DOWN,
    DEL_KEY,
    F1_KEY,
    F2_KEY,
    F3_KEY,
    F4_KEY,
    F5_KEY,
    F6_KEY,
    F7_KEY,
    F8_KEY,
    F9_KEY,
    F10_KEY,
    F11_KEY,
    F12_KEY,
};

typedef struct {
    int rows;
    int cols;
} ScreenSize;

void termInit(void);
void termRestore(void);
int termReadKey(void);
ScreenSize termGetScreenSize(void);
void termWrite(const char *s, int len);
void termGetCursorPos(int *row, int *col);
void termSetCursorPos(int row, int col);
void termClearScreen(void);
void termEnableAltBuf(void);
void termDisableAltBuf(void);
void termHideCursor(void);
void termShowCursor(void);
int termGetch(void);

#endif
