@echo off
echo Building CmdTextC Text Editor (MinGW/GCC)...
echo.

if not exist build mkdir build

echo Using gcc...
gcc -Wall -Wextra -O2 -std=c99 -o build\cmdtextc.exe src\main.c src\terminal.c src\buffer.c src\syntax.c src\display.c src\input.c src\fileio.c

if %ERRORLEVEL% EQU 0 (
    echo.
    echo Build successful! Output: build\cmdtextc.exe
    echo.
    echo Usage: build\cmdtextc.exe [filename]
) else (
    echo.
    echo Build FAILED.
    echo Make sure MinGW-w64 is installed and gcc is in your PATH.
)
pause
