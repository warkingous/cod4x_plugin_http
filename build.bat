@echo off
REM Build script for Windows using MinGW or MSVC

if exist build rmdir /s /q build
mkdir build
cd build

REM Try to use CMake if available
where cmake >nul 2>&1
if %ERRORLEVEL% EQU 0 (
    echo Using CMake...
    cmake ..
    cmake --build . --config Release
    echo.
    echo Build complete! Output: build\Release\cod4x_http_plugin.dll or build\cod4x_http_plugin.dll
    goto :end
)

REM Fallback to MinGW if available
where gcc >nul 2>&1
if %ERRORLEVEL% EQU 0 (
    echo Using MinGW GCC...
    echo Note: You may see "undefined reference" errors - this is normal!
    echo The CoD4X server will provide these functions at runtime.
    gcc -fPIC -O2 -Wall -std=c99 -I../include -shared -Wl,--enable-auto-import -o cod4x_http_plugin.dll ../src/main.c ../src/cJSON.c
    if exist cod4x_http_plugin.dll (
        echo.
        echo Build complete! Output: build\cod4x_http_plugin.dll
    ) else (
        echo.
        echo Build failed. Check errors above.
    )
    goto :end
)

echo Error: Neither CMake nor MinGW GCC found. Please install one of them.
exit /b 1

:end
cd ..

