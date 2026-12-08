#!/usr/bin/env bash
# Native Linux build of the simulator.
# Usage:  build/linux/build.sh [Release|Debug] [target]
#         target = Drones or an example name (camera_handle, ...); empty = build everything
# Output: build/linux/out/bin/

set -euo pipefail

BUILD_TYPE="${1:-Release}"
TARGET="${2:-}"
SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
SRC_DIR="$(cd "$SCRIPT_DIR/../../code" && pwd)"
OUT_DIR="$SCRIPT_DIR/out"

deps_hint() {
    echo "hint: system packages may be missing. Install them with:" >&2
    echo "        $SCRIPT_DIR/install-deps.sh" >&2
}

for tool in cmake c++; do
    command -v "$tool" >/dev/null || { echo "error: '$tool' not found" >&2; deps_hint; exit 1; }
done

# Configure only on the first run or when the build type changes.
if [[ ! -f "$OUT_DIR/CMakeCache.txt" || "$(cat "$OUT_DIR/.build_type" 2>/dev/null)" != "$BUILD_TYPE" ]]; then
    gen=()
    if [[ ! -f "$OUT_DIR/CMakeCache.txt" ]] && command -v ninja >/dev/null; then
        gen=(-G Ninja)
    fi
    echo "==> Configuring ($BUILD_TYPE)"
    cmake -S "$SRC_DIR" -B "$OUT_DIR" "${gen[@]}" -DCMAKE_BUILD_TYPE="$BUILD_TYPE" || { deps_hint; exit 1; }
    echo "$BUILD_TYPE" > "$OUT_DIR/.build_type"
fi

echo "==> Building ${TARGET:-all} ($BUILD_TYPE)"
cmake --build "$OUT_DIR" --parallel ${TARGET:+--target "$TARGET"} || { deps_hint; exit 1; }

echo "==> OK: Linux build succeeded"
echo "    Output: $OUT_DIR/bin"
