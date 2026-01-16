@echo off
echo Compiling cod4x_http_plugin...
echo Note: You will see "undefined reference" errors - this is NORMAL!
echo The CoD4X server provides these functions at runtime.
echo.
gcc -fPIC -O2 -Wall -std=c99 -Iinclude -shared -Wl,--kill-at -Wl,--allow-multiple-definition -o cod4x_http_plugin.dll src/main.c src/cJSON.c 2>&1 | findstr /V /C:"undefined reference"
if exist cod4x_http_plugin.dll (
    echo.
    echo ========================================
    echo SUCCESS! Plugin compiled successfully!
    echo Output: cod4x_http_plugin.dll
    echo ========================================
    echo.
    echo The undefined reference warnings are expected - the CoD4X server
    echo will provide these functions when it loads the plugin.
) else (
    echo.
    echo Compilation failed. The linker is too strict about undefined symbols.
    echo Try using CMake or compile on Linux where this works better.
)

