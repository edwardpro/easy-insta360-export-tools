#!/bin/bash
# Package a self-contained macOS .app + .dmg for xInstaEasyExport.
set -e
cd "$(dirname "$0")/.."

# Works on both Apple Silicon (/opt/homebrew) and Intel (/usr/local) Homebrew.
QT_PREFIX="${QT_PREFIX:-$(brew --prefix qt 2>/dev/null || echo /opt/homebrew/opt/qt)}"
APP=build/xInstaEasyExport.app

./scripts/build.sh

echo "==> macdeployqt (Qt frameworks + QML modules)"
# macdeployqt mangles already-deployed frameworks on incremental runs;
# always start from a clean deployment state
rm -rf "$APP/Contents/Frameworks" "$APP/Contents/PlugIns" "$APP/Contents/Resources/qml"
"$QT_PREFIX/bin/macdeployqt" "$APP" -qmldir=src/ui -qmldir=src/style -no-strip || true

echo "==> complete/repair framework deployment (Homebrew symlink workaround)"
python3 scripts/fix_frameworks.py "$APP"

echo "==> bundle ffmpeg/ffprobe + their dylibs"
cp "$(command -v ffmpeg)" "$(command -v ffprobe)" "$APP/Contents/MacOS/"
dylibbundler -od -b \
    -x "$APP/Contents/MacOS/ffmpeg" \
    -x "$APP/Contents/MacOS/ffprobe" \
    -d "$APP/Contents/Frameworks" \
    -p @executable_path/../Frameworks
python3 scripts/fix_frameworks.py "$APP"

echo "==> ad-hoc codesign (per component, then bundle)"
find "$APP/Contents/Frameworks" "$APP/Contents/PlugIns" -type f | while read -r f; do
    if file "$f" 2>/dev/null | grep -q Mach-O; then codesign --force --sign - "$f" 2>/dev/null || true; fi
done
find "$APP/Contents/Frameworks" -maxdepth 1 -name "*.framework" | while read -r fw; do
    codesign --force --sign - "$fw" 2>/dev/null || true
done
codesign --force --sign - "$APP"
codesign --verify --deep --strict "$APP" || { echo "ERROR: signature verification failed" >&2; exit 1; }

echo "==> create dmg"
STAGE=build/dmg-stage
rm -rf "$STAGE"; mkdir -p "$STAGE"
cp -R "$APP" "$STAGE/"
ln -s /Applications "$STAGE/Applications"
cp packaging/InstallerIcon.icns "$STAGE/.VolumeIcon.icns"
command -v SetFile >/dev/null && SetFile -a C "$STAGE" || true
hdiutil create -volname "xInstaEasyExport" -srcfolder "$STAGE" -ov -format UDZO \
    build/xInstaEasyExport.dmg >/dev/null
rm -rf "$STAGE"
mkdir -p dist
cp build/xInstaEasyExport.dmg dist/xInstaEasyExport-macos.dmg

echo
echo "Done:"
echo "  App: $APP"
echo "  DMG: build/xInstaEasyExport.dmg"