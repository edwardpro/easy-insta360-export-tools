#!/bin/bash
# Configure + build. Auto-detects Qt from Homebrew or aqt (~/Qt).
set -e
cd "$(dirname "$0")/.."

if [ -z "$QT_PREFIX" ]; then
    for p in /opt/homebrew/opt/qt /usr/local/opt/qt "$HOME/Qt/6.8.3/macos" "$HOME/Qt/6.8.2/macos"; do
        if [ -d "$p/lib/cmake/Qt6" ]; then QT_PREFIX="$p"; break; fi
    done
fi
if [ -z "$QT_PREFIX" ]; then
    echo "Qt6 not found. Install via: brew install qt  (or aqt install-qt mac desktop 6.8.3)" >&2
    exit 1
fi
echo "Using Qt: $QT_PREFIX"

cmake -S . -B build -G Ninja \
    -DCMAKE_BUILD_TYPE=Release \
    -DCMAKE_PREFIX_PATH="$QT_PREFIX"
cmake --build build
echo
echo "Run:  ./build/xInstaEasyExport   (dev binary)"
echo "Test: ./build/tst_core"