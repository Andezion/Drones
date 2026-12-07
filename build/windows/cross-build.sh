#!/usr/bin/env bash

set -euo pipefail

BUILD_TYPE="${1:-Release}"
SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
SRC_DIR="$(cd "$SCRIPT_DIR/../../code" && pwd)"
OUT_DIR="$SCRIPT_DIR/out-cross"

for tool in cmake x86_64-w64-mingw32-g++; do
    command -v "$tool" >/dev/null || { echo "error: '$tool' not found (see install hints at the top of this script)" >&2; exit 1; }
done

echo "==> Configuring for Windows x86_64 ($BUILD_TYPE)"
cmake -S "$SRC_DIR" -B "$OUT_DIR" \
    -DCMAKE_TOOLCHAIN_FILE="$SCRIPT_DIR/mingw-toolchain.cmake" \
    -DCMAKE_BUILD_TYPE="$BUILD_TYPE"

echo "==> Building"
cmake --build "$OUT_DIR" --parallel

echo "==> OK: Windows cross-build succeeded"
echo "    Output: $OUT_DIR/Drones.exe"
