#!/usr/bin/env bash
# SPDX-License-Identifier: GPL-3.0-or-later
# Linux packaging: build -> AppDir (binary + ffmpeg + desktop + icon) -> AppImage (or tar.gz fallback).
# Usage: ./scripts/package_linux.sh   [QT_PREFIX=/path/to/qt]
set -euo pipefail
cd "$(dirname "$0")/.."

QT_PREFIX="${QT_PREFIX:-}"
if [[ -z "$QT_PREFIX" ]]; then
    for p in /usr/lib/x86_64-linux-gnu/cmake/Qt6 /usr/lib/cmake/Qt6 /opt/qt6; do
        [[ -d "$p" ]] && QT_PREFIX="$(dirname "$(dirname "$p")")" && break
    done
fi
echo "==> Qt prefix: ${QT_PREFIX:-system}"

BUILD=build-linux
cmake -S . -B "$BUILD" -DCMAKE_BUILD_TYPE=Release \
      ${QT_PREFIX:+-DCMAKE_PREFIX_PATH="$QT_PREFIX"}
cmake --build "$BUILD" -j"$(nproc)"

BIN="$BUILD/xInstaEasyExport"
[[ -x "$BIN" ]] || { echo "executable not found: $BIN" >&2; exit 1; }

APPDIR="$BUILD/AppDir"
rm -rf "$APPDIR"
mkdir -p "$APPDIR/usr/bin" "$APPDIR/usr/share/applications" \
         "$APPDIR/usr/share/icons/hicolor/512x512/apps"
cp "$BIN" "$APPDIR/usr/bin/"
cp packaging/xInstaEasyExport.desktop "$APPDIR/usr/share/applications/"
cp packaging/AppIcon.png "$APPDIR/usr/share/icons/hicolor/512x512/apps/xInstaEasyExport.png"
ln -sf usr/share/applications/xInstaEasyExport.desktop "$APPDIR/xInstaEasyExport.desktop"
ln -sf usr/bin/xInstaEasyExport "$APPDIR/AppRun"

# bundle ffmpeg/ffprobe so the package is self-contained
for t in ffmpeg ffprobe; do
    if command -v "$t" >/dev/null; then cp "$(command -v "$t")" "$APPDIR/usr/bin/";
    else echo "WARNING: $t not on PATH; package will rely on system ffmpeg." >&2; fi
done

mkdir -p dist
if command -v linuxdeployqt >/dev/null 2>&1; then
    echo "==> linuxdeployqt (AppImage)"
    linuxdeployqt "$APPDIR/usr/share/applications/xInstaEasyExport.desktop" \
        -qmldir=src/ui -bundle-non-qt-libs -appimage \
        -executable="$APPDIR/usr/bin/ffmpeg" -executable="$APPDIR/usr/bin/ffprobe" || true
    # linuxdeployqt writes the AppImage next to the .desktop or cwd; collect it
    found=$(find . -maxdepth 2 -name "*.AppImage" -newer "$BIN" | head -1)
    if [[ -n "$found" ]]; then mv "$found" dist/xInstaEasyExport-linux-x86_64.AppImage; fi
elif command -v linuxdeploy >/dev/null 2>&1; then
    echo "==> linuxdeploy (AppImage)"
    linuxdeploy --appdir "$APPDIR" --plugin qt --output appimage \
        -d "$APPDIR/usr/share/applications/xInstaEasyExport.desktop" \
        -i "$APPDIR/usr/share/icons/hicolor/512x512/apps/xInstaEasyExport.png" || true
    found=$(find . -maxdepth 2 -name "*.AppImage" -newer "$BIN" | head -1)
    if [[ -n "$found" ]]; then mv "$found" dist/xInstaEasyExport-linux-x86_64.AppImage; fi
fi

if [[ -f dist/xInstaEasyExport-linux-x86_64.AppImage ]]; then
    echo "==> artifact: dist/xInstaEasyExport-linux-x86_64.AppImage"
else
    echo "==> no AppImage tool; falling back to portable tar.gz"
    tar -czf dist/xInstaEasyExport-linux-x86_64.tar.gz -C "$APPDIR" .
    echo "==> artifact: dist/xInstaEasyExport-linux-x86_64.tar.gz (run usr/bin/xInstaEasyExport; needs system Qt6)"
fi