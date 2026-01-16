cmake_minimum_required(VERSION 3.10)
project(cod4x_http_plugin)

set(CMAKE_C_STANDARD 99)
set(CMAKE_C_STANDARD_REQUIRED ON)

# Platform-specific settings
if(WIN32)
    set(TARGET_NAME cod4x_http_plugin)
else()
    set(TARGET_NAME cod4x_http_plugin)
endif()

# Source files
set(SOURCES
    src/main.c
    src/cJSON.c
)

# Include directories
include_directories(include)

# Compiler flags
if(MSVC)
    add_compile_options(/W4)
    add_compile_definitions(_CRT_SECURE_NO_WARNINGS)
else()
    add_compile_options(-Wall -Wextra -fPIC)
endif()

# Create shared library
add_library(${TARGET_NAME} SHARED ${SOURCES})

# Allow undefined symbols (they will be provided by the CoD4X server at runtime)
if(UNIX)
    set_target_properties(${TARGET_NAME} PROPERTIES
        LINK_FLAGS "-Wl,--allow-shlib-undefined"
    )
elseif(WIN32 AND MINGW)
    # MinGW: allow undefined symbols
    set_target_properties(${TARGET_NAME} PROPERTIES
        LINK_FLAGS "-Wl,--unresolved-symbols=ignore-all"
    )
elseif(MSVC)
    # MSVC: force creation of DLL even with unresolved symbols
    set_target_properties(${TARGET_NAME} PROPERTIES
        LINK_FLAGS "/FORCE:UNRESOLVED"
    )
endif()

# Set output directory
set_target_properties(${TARGET_NAME} PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}
    LIBRARY_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}
)

