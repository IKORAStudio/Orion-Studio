#!/usr/bin/env bash

set -euo pipefail

PROJECT_ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
cd "$PROJECT_ROOT"

CXX="${CXX:-clang++}"

OUTPUT_DIR="build"
OUTPUT_FILE="$OUTPUT_DIR/orion-cli.exe"

echo "======================================"
echo "       ORION CLI BUILD SYSTEM"
echo "======================================"

if ! command -v "$CXX" >/dev/null 2>&1; then
    echo "ERROR: C++ compiler '$CXX' not found."
    exit 1
fi

mkdir -p "$OUTPUT_DIR"

echo "[1/2] Compiling Orion CLI..."

"$CXX" \
    -std=c++17 \
    -Wall \
    -Wextra \
    -Wpedantic \
    -g \
    -Iinclude \
    src/main.cpp \
    src/CommandParser.cpp \
    src/Commands.cpp \
    src/Compiler.cpp \
    src/Process.cpp \
    -o "$OUTPUT_FILE"

echo "[2/2] Build completed."

echo ""
echo "SUCCESS!"
echo "Executable: $OUTPUT_FILE"
echo "======================================"