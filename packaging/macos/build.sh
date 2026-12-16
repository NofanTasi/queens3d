#!/usr/bin/env bash
# Build and package queens3d for macOS (run from the repo root).
# Needs: cmake and Qt 6, e.g. `brew install cmake qt` (then CMAKE_PREFIX_PATH is picked up below).
# Result: dist/queens3d-macos.dmg  (unsigned: right-click > Open the first time)
set -euo pipefail
PREFIX_ARGS=()
if command -v brew >/dev/null 2>&1 && brew --prefix qt >/dev/null 2>&1; then
  PREFIX_ARGS=(-DCMAKE_PREFIX_PATH="$(brew --prefix qt)")
fi
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release "${PREFIX_ARGS[@]}"
cmake --build build -j
# macdeployqt may be on PATH (Qt installer / CI) or under the Homebrew prefix
MDQ=$(command -v macdeployqt || echo "$(brew --prefix qt)/bin/macdeployqt")
"$MDQ" build/queens3d.app -dmg
mkdir -p dist && mv build/queens3d.dmg dist/queens3d-macos.dmg
echo "Done: dist/queens3d-macos.dmg"
