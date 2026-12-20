#!/usr/bin/env bash
# Builds "dist/Sonic Advance 3.app" from ./sa3: a self-contained bundle (its libraries, the Lua game data,
# the sample mods and an icon inside) that runs from /Applications or anywhere else.
#
#   scripts/package_macos_app.sh          the .app
#   scripts/package_macos_app.sh --dmg    the .app and a disk image of it
#
# The ROM is never bundled: on first launch the app asks for it, or reads baserom_sa3.gba from
# ~/Library/Application Support/sa3mac/SonicAdvance3/ or from beside the .app.
set -euo pipefail

ROOT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
DIST_DIR="$ROOT_DIR/dist"
APP_NAME="Sonic Advance 3.app"
APP_DIR="$DIST_DIR/$APP_NAME"
CONTENTS_DIR="$APP_DIR/Contents"
MACOS_DIR="$CONTENTS_DIR/MacOS"
FRAMEWORKS_DIR="$CONTENTS_DIR/Frameworks"
RESOURCES_DIR="$CONTENTS_DIR/Resources"
EXE_NAME="sa3"
BINARY="${SA3_BINARY:-$ROOT_DIR/sa3}"
VERSION="${SA3_VERSION:-1.0.0}"
BREW_PREFIX="$(brew --prefix 2>/dev/null || echo /opt/homebrew)"
MAKE_DMG=0
[[ "${1:-}" == "--dmg" ]] && MAKE_DMG=1

if [[ ! -x "$BINARY" ]]; then
    echo "package_macos_app: $BINARY is not built (run: make rom)" >&2
    exit 1
fi

python3 "$ROOT_DIR/scripts/build_default_mods.py" >/dev/null

rm -rf "$APP_DIR"
mkdir -p "$MACOS_DIR" "$FRAMEWORKS_DIR" "$RESOURCES_DIR"

# 1. The executable
cp "$BINARY" "$MACOS_DIR/$EXE_NAME"
chmod 755 "$MACOS_DIR/$EXE_NAME"

# 2. Info.plist
cat > "$CONTENTS_DIR/Info.plist" <<EOF
<?xml version="1.0" encoding="UTF-8"?>
<!DOCTYPE plist PUBLIC "-//Apple//DTD PLIST 1.0//EN" "http://www.apple.com/DTDs/PropertyList-1.0.dtd">
<plist version="1.0">
<dict>
    <key>CFBundleDevelopmentRegion</key>
    <string>en</string>
    <key>CFBundleDisplayName</key>
    <string>Sonic Advance 3</string>
    <key>CFBundleExecutable</key>
    <string>$EXE_NAME</string>
    <key>CFBundleIconFile</key>
    <string>AppIcon</string>
    <key>CFBundleIdentifier</key>
    <string>com.sfrmacports.sa3mac</string>
    <key>CFBundleInfoDictionaryVersion</key>
    <string>6.0</string>
    <key>CFBundleName</key>
    <string>Sonic Advance 3</string>
    <key>CFBundlePackageType</key>
    <string>APPL</string>
    <key>CFBundleShortVersionString</key>
    <string>$VERSION</string>
    <key>CFBundleVersion</key>
    <string>$VERSION</string>
    <key>LSApplicationCategoryType</key>
    <string>public.app-category.action-games</string>
    <key>LSMinimumSystemVersion</key>
    <string>13.0</string>
    <key>NSHighResolutionCapable</key>
    <true/>
    <key>NSSupportsAutomaticGraphicsSwitching</key>
    <true/>
    <key>GCSupportsControllerUserInteraction</key>
    <true/>
</dict>
</plist>
EOF

# 3. Libraries: every non-system library the executable needs, and theirs in turn, into Contents/Frameworks,
#    each one loaded from there.
bundle_lib() {
    local src="$1" base resolved
    base="$(basename "$src")"
    [[ -e "$FRAMEWORKS_DIR/$base" ]] && return 0
    resolved="$(python3 -c 'import os, sys; print(os.path.realpath(sys.argv[1]))' "$src")"
    if [[ ! -f "$resolved" ]]; then
        echo "package_macos_app: missing library '$src'" >&2
        exit 1
    fi
    cp "$resolved" "$FRAMEWORKS_DIR/$base"
    chmod 755 "$FRAMEWORKS_DIR/$base"
    install_name_tool -id "@executable_path/../Frameworks/$base" "$FRAMEWORKS_DIR/$base" 2>/dev/null
    relink "$FRAMEWORKS_DIR/$base"
}

relink() {
    local target="$1" dep base
    while IFS= read -r dep; do
        case "$dep" in
            "$BREW_PREFIX"/*|/opt/homebrew/*|/usr/local/*)
                base="$(basename "$dep")"
                bundle_lib "$dep"
                install_name_tool -change "$dep" "@executable_path/../Frameworks/$base" "$target" 2>/dev/null
                ;;
        esac
    done < <(otool -L "$target" | tail -n +2 | awk '{print $1}')
}

relink "$MACOS_DIR/$EXE_NAME"
# sdl2-compat opens SDL3 by name at run time, so otool does not list it
if [[ -e "$FRAMEWORKS_DIR/libSDL2-2.0.0.dylib" && -e "$BREW_PREFIX/opt/sdl3/lib/libSDL3.0.dylib" ]]; then
    bundle_lib "$BREW_PREFIX/opt/sdl3/lib/libSDL3.0.dylib"
    ln -sf "libSDL3.0.dylib" "$FRAMEWORKS_DIR/libSDL3.dylib"
fi

if otool -L "$MACOS_DIR/$EXE_NAME" "$FRAMEWORKS_DIR"/*.dylib | grep -E "^[[:space:]]+(/opt/homebrew|/usr/local)/" >/dev/null; then
    echo "package_macos_app: a library is still loaded from outside the bundle:" >&2
    otool -L "$MACOS_DIR/$EXE_NAME" "$FRAMEWORKS_DIR"/*.dylib | grep -E "^[[:space:]]+(/opt/homebrew|/usr/local)/" >&2
    exit 1
fi

# 4. Icon
ICONSET_DIR="$DIST_DIR/AppIcon.iconset"
rm -rf "$ICONSET_DIR"
mkdir -p "$ICONSET_DIR"
python3 "$ROOT_DIR/scripts/assets/make_app_icon.py" "$ICONSET_DIR"
iconutil -c icns "$ICONSET_DIR" -o "$RESOURCES_DIR/AppIcon.icns"
rm -rf "$ICONSET_DIR"

# 5. Game data: the Lua content (copied to the user's vanilla/ folder on launch) and the sample mods
mkdir -p "$RESOURCES_DIR/data" "$RESOURCES_DIR/mods"
rsync -a --exclude '.DS_Store' "$ROOT_DIR/data/lua" "$RESOURCES_DIR/data/"
cp "$ROOT_DIR/mods/100_percent_save.zip" "$ROOT_DIR/mods/all_chao.zip" "$RESOURCES_DIR/mods/"

# 6. Sign (ad hoc, or with SA3_SIGN_IDENTITY)
SIGN_ID="${SA3_SIGN_IDENTITY:--}"
for lib in "$FRAMEWORKS_DIR"/*.dylib; do
    [[ -L "$lib" ]] || codesign --force --sign "$SIGN_ID" "$lib" 2>/dev/null
done
codesign --force --sign "$SIGN_ID" "$APP_DIR" 2>/dev/null
codesign --verify --deep --strict "$APP_DIR"

echo "$APP_DIR"

# 7. Disk image
if [[ "$MAKE_DMG" == 1 ]]; then
    DMG_STAGE="$DIST_DIR/dmg_stage"
    DMG_PATH="$DIST_DIR/sa3-macos-arm64.dmg"
    rm -rf "$DMG_STAGE" "$DMG_PATH"
    mkdir -p "$DMG_STAGE"
    cp -R "$APP_DIR" "$DMG_STAGE/$APP_NAME"
    ln -s /Applications "$DMG_STAGE/Applications"
    cp "$ROOT_DIR/src/platform/mac/package/README.txt" "$DMG_STAGE/README.txt"
    hdiutil create -quiet -volname "Sonic Advance 3" -srcfolder "$DMG_STAGE" -ov -format UDZO "$DMG_PATH"
    rm -rf "$DMG_STAGE"
    echo "$DMG_PATH"
fi
