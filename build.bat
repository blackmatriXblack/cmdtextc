@echo off
echo Building CmdTextC Text Editor...
echo.

if not exist build mkdir build

set CFLAGS=/nologo /W3 /O2 /Zi /D_CRT_SECURE_NO_WARNINGS /D_CRT_NONSTDC_NO_WARNINGS

echo Using MSVC cl.exe...
cl.exe %CFLAGS% /Febuild\cmdtextc.exe src\main.c src\terminal.c src\buffer.c src\syntax.c src\display.c src\input.c src\fileio.c /link user32.lib

if %ERRORLEVEL% EQU 0 (
    echo.
    echo Build successful! Output: build\cmdtextc.exe
    echo.
    echo Usage: build\cmdtextc.exe [filename]
) else (
    echo.
    echo Build FAILED with error code %ERRORLEVEL%
    echo Try running from a Visual Studio Developer Command Prompt.
)

echo.
pause
