#!/usr/bin/env bash

set -euo pipefail

BUILD_TYPE="${1:-Release}"
SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
SRC_DIR="$(cd "$SCRIPT_DIR/../../code" && pwd)"
OUT_DIR="$SCRIPT_DIR/out"

for tool in cmake c++; do
    command -v "$tool" >/dev/null || { echo "error: '$tool' not found" >&2; exit 1; }
done

echo "==> Configuring ($BUILD_TYPE)"
cmake -S "$SRC_DIR" -B "$OUT_DIR" -DCMAKE_BUILD_TYPE="$BUILD_TYPE"

echo "==> Building"
cmake --build "$OUT_DIR" --parallel

echo "==> OK: Linux build succeeded"
echo "    Run: $OUT_DIR/Drones"
