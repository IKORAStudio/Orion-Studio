#!/usr/bin/env bash
# Build compiler Orion di MSYS2 MINGW64.
# Membutuhkan mingw-w64-x86_64-llvm dan clang.

set -e

CXX="${CXX:-clang++}"

$CXX \
    $(llvm-config --cxxflags) \
    -std=c++17 \
    -fexceptions \
    main.cpp \
    -o orion.exe \
    $(llvm-config --ldflags --system-libs --libs core)

echo "OK: orion.exe"