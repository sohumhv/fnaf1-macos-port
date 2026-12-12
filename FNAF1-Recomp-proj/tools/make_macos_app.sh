#!/bin/sh
# Wrap a built fnaf_macos and your own fnaf1.pak in a double-clickable app.
#
#   [ICON_IMAGE=<extracted game frame>.png] tools/make_macos_app.sh <build dir> <fnaf1.pak> [app path]
#
# The default app path is ~/Applications/Five Nights at Freddy's.app. The app holds your game
# data, so keep it on your own machine. It uses the SDL3 library the binary
# was linked against.
set -eu

if [ $# -lt 2 ] || [ $# -gt 3 ]; then
    echo "usage: $0 <build dir> <fnaf1.pak> [app path]" >&2
    exit 2
fi
BIN="$1/fnaf_macos"
PAK="$2"
DEFAULT_APP="$HOME/Applications/Five Nights at Freddy's.app"
APP="${3:-$DEFAULT_APP}"
[ -x "$BIN" ] || { echo "no binary at $BIN" >&2; exit 1; }
[ -f "$PAK" ] || { echo "no pak at $PAK" >&2; exit 1; }
case "$APP" in
    *.app) ;;
    *) echo "app path must end in .app: $APP" >&2; exit 2 ;;
esac

mkdir -p "$APP/Contents/MacOS" "$APP/Contents/Resources"
cp -f "$BIN" "$APP/Contents/MacOS/fnaf_macos"
# SDL_GetBasePath() is Contents/Resources inside a bundle.
cp -f "$PAK" "$APP/Contents/Resources/fnaf1.pak"
# The icon is the one built into your own copy of the game: set GAME_EXE to
# FiveNightsatFreddys.exe (or ICON_IMAGE to any PNG). Without either, a plain
# placeholder is drawn.
ICON="${ICON_IMAGE:-}"
DEFAULT_EXE="$HOME/Documents/Five Nights at Freddy\xe2\x80\x99s - Steam Copy/Five Nights at Freddy\xe2\x80\x99s/FiveNightsatFreddys.exe"
if [ -z "$ICON" ]; then
    EXE="${GAME_EXE:-}"
    if [ -z "$EXE" ] && [ -f "$(printf "$DEFAULT_EXE")" ]; then EXE="$(printf "$DEFAULT_EXE")"; fi
    if [ -n "$EXE" ] && python3 "$(dirname "$0")/extract_exe_icon.py" "$EXE" "${TMPDIR:-/tmp}/fnaf_exe_icon.png" >/dev/null 2>&1; then
        ICON="${TMPDIR:-/tmp}/fnaf_exe_icon.png"
    fi
fi
python3 "$(dirname "$0")/make_app_icon.py" "$APP/Contents/Resources/AppIcon.icns" "$ICON"
cat > "$APP/Contents/Info.plist" <<'PLIST'
<?xml version="1.0" encoding="UTF-8"?>
<!DOCTYPE plist PUBLIC "-//Apple//DTD PLIST 1.0//EN" "http://www.apple.com/DTDs/PropertyList-1.0.dtd">
<plist version="1.0">
<dict>
    <key>CFBundleExecutable</key><string>fnaf_macos</string>
    <key>CFBundleIdentifier</key><string>local.fnaf1recomp</string>
    <key>CFBundleName</key><string>Five Nights at Freddy's</string>
    <key>CFBundleDisplayName</key><string>Five Nights at Freddy's</string>
    <key>CFBundleIconFile</key><string>AppIcon</string>
    <key>CFBundlePackageType</key><string>APPL</string>
    <key>CFBundleShortVersionString</key><string>2.193</string>
    <key>NSHighResolutionCapable</key><true/>
</dict>
</plist>
PLIST
codesign --force --sign - "$APP"
echo "installed $APP"
