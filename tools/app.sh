#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-only
# The editor as a desktop app (app/, Tauri), with the website of the last build in it (tools/site.sh first).
#   tools/app.sh [VERSION] [--install] [--drive]     -> build/app/Tugboat Editor.app   (Linux: build/app/tugboat-editor)
#   --install: into /Applications (macOS), in place of the one there. --drive: the test build (app/Cargo.toml)
# Needs Rust and rsvg-convert (librsvg). Signed for this Mac only: it is for testing, not for others to download.
set -e
cd "$(dirname "$0")/.."
VER=dev INSTALL=0 DRIVE=
for a in "$@"; do
    case "$a" in --install) INSTALL=1 ;; --drive) DRIVE="--features drive" ;; *) VER="$a" ;; esac
done
[ -f build/site/webapp/editor/index.html ] || { echo "app.sh: no website in build/site (tools/site.sh first)"; exit 1; }
command -v rsvg-convert >/dev/null || { echo "app.sh: rsvg-convert is missing (brew install librsvg)"; exit 1; }
OUT=build/app
mkdir -p "$OUT"
rm -rf "$OUT/site"
cp -R build/site "$OUT/site"
rm -f "$OUT/site/webapp/editor/t.html"
rsvg-convert -w 512 -h 512 assets/brand/icon.svg -o "$OUT/icon.png"
touch app/src/main.rs                                # (the pages are read when it compiles)
TUGBOAT_VERSION="$VER" cargo build --release --locked --manifest-path app/Cargo.toml --target-dir "$OUT/target" $DRIVE
BIN="$OUT/target/release/tugboat-editor"
if [ "$(uname)" != Darwin ]; then
    cp "$BIN" "$OUT/tugboat-editor"
    echo "app: $OUT/tugboat-editor"
    exit 0
fi
APP="$OUT/Tugboat Editor.app"
rm -rf "$APP" "$OUT/icon.iconset"
mkdir -p "$APP/Contents/MacOS" "$APP/Contents/Resources" "$OUT/icon.iconset"
for s in 16 32 128 256 512; do
    rsvg-convert -w $s -h $s assets/brand/icon.svg -o "$OUT/icon.iconset/icon_${s}x$s.png"
    rsvg-convert -w $((s * 2)) -h $((s * 2)) assets/brand/icon.svg -o "$OUT/icon.iconset/icon_${s}x$s@2x.png"
done
iconutil -c icns "$OUT/icon.iconset" -o "$APP/Contents/Resources/icon.icns"
cp "$BIN" "$APP/Contents/MacOS/tugboat-editor"
cat > "$APP/Contents/Info.plist" <<P
<?xml version="1.0" encoding="UTF-8"?>
<!DOCTYPE plist PUBLIC "-//Apple//DTD PLIST 1.0//EN" "http://www.apple.com/DTDs/PropertyList-1.0.dtd">
<plist version="1.0"><dict>
  <key>CFBundleName</key><string>Tugboat Editor</string>
  <key>CFBundleIdentifier</key><string>io.github.tugboat-synth.editor</string>
  <key>CFBundleExecutable</key><string>tugboat-editor</string>
  <key>CFBundleIconFile</key><string>icon</string>
  <key>CFBundlePackageType</key><string>APPL</string>
  <key>CFBundleShortVersionString</key><string>$VER</string>
  <key>LSMinimumSystemVersion</key><string>12.0</string>
  <key>NSHighResolutionCapable</key><true/>
  <key>NSBluetoothAlwaysUsageDescription</key><string>To reach an FM-1 over Bluetooth MIDI.</string>
</dict></plist>
P
codesign --force --sign - "$APP" 2>/dev/null
echo "app: $APP ($VER)"
if [ $INSTALL = 1 ]; then
    [ -z "$DRIVE" ] || { echo "app.sh: the test build is not for installing"; exit 1; }
    rm -rf "/Applications/Tugboat Editor.app"
    cp -R "$APP" /Applications/
    echo "installed: /Applications/Tugboat Editor.app (if it is open: quit it and open it again)"
fi
