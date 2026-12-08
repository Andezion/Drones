#!/usr/bin/env bash

set -euo pipefail

ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
NAME="${1:-Drones}"
CFG="${2:-Release}"

case "$NAME" in
    list)
        echo Drones
        for f in "$ROOT"/code/examples/*.cpp; do basename "$f" .cpp; done
        exit 0 ;;
    deps)
        exec "$ROOT/build/linux/install-deps.sh" ;;
esac

if [[ "$NAME" != Drones && ! -f "$ROOT/code/examples/$NAME.cpp" ]]; then
    echo "error: unknown name '$NAME'. Valid names:" >&2
    "$0" list >&2
    exit 1
fi

case "$(uname -s)" in
    MINGW*|MSYS*|CYGWIN*)
        exec cmd.exe //c "$(cygpath -w "$ROOT/run.bat")" "$NAME" "$CFG" ;;
esac

"$ROOT/build/linux/build.sh" "$CFG" "$NAME"

BIN_DIR="$ROOT/build/linux/out/bin"
[[ -x "$BIN_DIR/$NAME" ]] || { echo "error: $NAME was not built. Run './run.sh list' to see valid names." >&2; exit 1; }

echo "==> Running $NAME"
cd "$BIN_DIR"
exec "./$NAME"
