#!/usr/bin/env bash
# Build and package queens3d for macOS (run from the repo root).
# Qt 6 is located, in this order, from: an already-set Qt environment (CMAKE_PREFIX_PATH / Qt6_DIR / QT_ROOT_DIR,
# e.g. set by the Qt installer or CI), Homebrew (`brew install cmake qt`), or MacPorts
# (`sudo port install cmake qt6-qtbase`, Qt under /opt/local/libexec/qt6).
# Result: dist/queens3d-macos.dmg  (unsigned: right-click > Open the first time)
set -euo pipefail

QT_PREFIX=""
PREFIX_ARGS=()
if [ -z "${CMAKE_PREFIX_PATH:-}" ] && [ -z "${Qt6_DIR:-}" ] && [ -z "${QT_ROOT_DIR:-}" ]; then
  candidates=()
  if command -v brew >/dev/null 2>&1; then candidates+=("$(brew --prefix qt 2>/dev/null || true)"); fi
  candidates+=("/opt/local/libexec/qt6")
  for p in "${candidates[@]}"; do
    # `brew --prefix qt` prints a path even when Qt is NOT installed, so check that it really contains Qt 6
    if [ -n "$p" ] && [ -d "$p/lib/cmake/Qt6" ]; then QT_PREFIX="$p"; PREFIX_ARGS=(-DCMAKE_PREFIX_PATH="$p"); break; fi
  done
  if [ -z "$QT_PREFIX" ]; then echo "error: Qt 6 not found (see header of this script)" >&2; exit 1; fi
fi

cmake -S . -B build -DCMAKE_BUILD_TYPE=Release ${PREFIX_ARGS[@]+"${PREFIX_ARGS[@]}"}
cmake --build build -j ${QUEENS3D_VERBOSE:+--verbose}

MDQ=$(command -v macdeployqt || true)
if [ -z "$MDQ" ] && [ -n "$QT_PREFIX" ]; then MDQ="$QT_PREFIX/bin/macdeployqt"; fi
if [ -z "$MDQ" ] && [ -n "${QT_ROOT_DIR:-}" ]; then MDQ="$QT_ROOT_DIR/bin/macdeployqt"; fi
[ -x "$MDQ" ] || { echo "error: macdeployqt not found" >&2; exit 1; }
"$MDQ" build/queens3d.app -dmg
mkdir -p dist && mv build/queens3d.dmg dist/queens3d-macos.dmg
echo "Done: dist/queens3d-macos.dmg"
