# Building the CoD4X HTTP Plugin

This plugin has been rewritten in C for better cross-platform compatibility. It can be compiled on both Linux and Windows.

## Prerequisites

### Linux
- GCC or Clang compiler
- CMake 3.10+ (optional, but recommended)
- Make (if not using CMake)

### Windows
- MinGW-w64 or MSVC compiler
- CMake 3.10+ (optional, but recommended)

## Building

### Linux

**Using the build script (recommended):**
```bash
./build.sh
```

**Using CMake directly:**
```bash
mkdir build
cd build
cmake ..
cmake --build .
```

**Using Make:**
```bash
make clean
make
```

The output will be: `cod4x_http_plugin.so` (or `build/cod4x_http_plugin.so` if using CMake)

### Windows

**Using the build script (recommended):**
```batch
build.bat
```

**Using CMake directly:**
```batch
mkdir build
cd build
cmake ..
cmake --build . --config Release
```

**Using MinGW directly:**
```batch
gcc -fPIC -O2 -Wall -std=c99 -Iinclude -shared -o cod4x_http_plugin.dll src/main.c src/cJSON.c
```

The output will be: `cod4x_http_plugin.dll` (or `build/Release/cod4x_http_plugin.dll` if using CMake)

## Project Structure

```
cod4x_plugin_http/
├── include/              # Header files
│   ├── plugin_declarations.h
│   ├── structs.h
│   ├── functions.h
│   └── cjson/
│       └── cJSON.h
├── src/                  # Source files
│   ├── main.c           # Main plugin code
│   └── cJSON.c          # JSON parser library
├── CMakeLists.txt       # CMake build configuration
├── Makefile             # Makefile for Linux
├── build.sh             # Linux build script
└── build.bat            # Windows build script
```

## Dependencies

The plugin uses the **cJSON** library for JSON parsing, which is included as a single-file library in `src/cJSON.c`. No external dependencies are required.

## Important Notes

### Undefined Reference Errors (Expected!)

When compiling, you may see linker errors like:
```
undefined reference to `Plugin_Printf'
undefined reference to `Plugin_Scr_GetString'
```

**This is completely normal and expected!** These functions are provided by the CoD4X server at runtime when the plugin is loaded. The plugin is a shared library that will be dynamically linked by the server.

The build scripts are configured to handle this, but if you're compiling manually, you may need to:
- **Linux**: Add `-Wl,--allow-shlib-undefined` to your linker flags
- **Windows**: The DLL format allows undefined symbols by default, but MinGW may show warnings

## Troubleshooting

### Linux: "fPIC" errors
Make sure you're using the `-fPIC` flag when compiling. This is already included in the Makefile and CMakeLists.txt.

### Windows: DLL not found
Make sure the compiled DLL is placed in the CoD4X server's plugin directory and that all required runtime libraries (if using MSVC) are available.

### Compilation errors about missing headers
Ensure the `include` directory is in the include path. The build scripts and Makefile handle this automatically.

### Linker errors about undefined symbols
These are expected! The CoD4X server provides these functions at runtime. The plugin will work correctly when loaded by the server.

