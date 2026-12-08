# Toolchain Linux -> Windows x86-64 com Clang (LLVM-MinGW, github.com/mstorsjo/llvm-mingw). Usado por
# scripts/build_windows.sh quando LLVM_MINGW aponta para a pasta do toolchain.
set(CMAKE_SYSTEM_NAME Windows)
set(CMAKE_SYSTEM_PROCESSOR x86_64)
set(_llvm "$ENV{LLVM_MINGW}/bin/x86_64-w64-mingw32")
set(CMAKE_C_COMPILER ${_llvm}-clang)
set(CMAKE_CXX_COMPILER ${_llvm}-clang++)
set(CMAKE_RC_COMPILER ${_llvm}-windres)
set(CMAKE_FIND_ROOT_PATH "$ENV{LLVM_MINGW}/x86_64-w64-mingw32")
set(CMAKE_FIND_ROOT_PATH_MODE_PROGRAM NEVER) # glslc e afins vêm do Linux
set(CMAKE_FIND_ROOT_PATH_MODE_LIBRARY ONLY)
set(CMAKE_FIND_ROOT_PATH_MODE_INCLUDE ONLY)
set(CMAKE_FIND_ROOT_PATH_MODE_PACKAGE ONLY)
