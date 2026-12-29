#!/bin/bash
# Run from the repository root with the universal Qt SDK on PATH.
set -euo pipefail
case "${1:-}" in
    x64) arch=x86_64; build=build ;;
    arm64) arch=arm64; build=build-arm64 ;;
    *) echo "Usage: $0 arm64|x64" >&2; exit 2 ;;
esac

stage=$(mktemp -d "$PWD/$build/package.XXXXXX")
trap 'rm -rf "$stage"' EXIT
cmake --install "$build" --prefix "$stage" --config Release
app="$stage/Candle.app"
contents="$app/Contents"
# Include only the drivers used by Candle. Other Qt database drivers
# depend on external client libraries that are absent on a clean Mac.
plugins=$(qmake -query QT_INSTALL_PLUGINS)
extra=()
for plugin in platforms/libqcocoa styles/libqmacstyle sqldrivers/libqsqlite \
              multimedia/libdarwinmediaplugin tls/libqsecuretransportbackend \
              imageformats/libq{gif,ico,jpeg,svg} iconengines/libqsvgicon; do
    dest="$contents/PlugIns/$plugin.dylib"
    mkdir -p "$(dirname "$dest")"
    cp "$plugins/$plugin.dylib" "$dest"
    extra+=("-executable=$dest")
done
macdeployqt "$app" -no-plugins -no-codesign "${extra[@]}"
printf '[Paths]\nPlugins = PlugIns\n' > "$contents/Resources/qt.conf"
for path in MacOS/Candle Frameworks/libcustomwidgets.dylib PlugIns/platforms/libqcocoa.dylib \
            PlugIns/sqldrivers/libqsqlite.dylib PlugIns/multimedia/libdarwinmediaplugin.dylib \
            Resources/translations/candle_ru.qm Resources/help/candle.qhc; do
    test -s "$contents/$path" || { echo "Missing $path" >&2; exit 1; }
done

# Qt ships universal libraries. Only keep the architecture of this image.
while IFS= read -r -d '' binary; do
    [[ $(file -b "$binary") == *Mach-O* ]] || continue
    lipo "$binary" -verify_arch "$arch"
    if [[ $(lipo -archs "$binary") != "$arch" ]]; then
        lipo "$binary" -thin "$arch" -output "$binary"
    fi
    if [[ "$binary" != "$contents/MacOS/Candle" ]]; then
        codesign --force --sign - "$binary"
    fi
done < <(find "$contents" -type f -print0)
codesign --force --deep --sign - "$app"
codesign --verify --deep --strict "$app"

if [[ $(uname -m) == "$arch" ]]; then
    "$contents/MacOS/Candle" --version
    python3 tools/test_mcp.py "$contents/MacOS/Candle"
fi

ln -s /Applications "$stage/Applications"
image="candle-$(cat "$build/build-label.txt")-macos-$1.dmg"
hdiutil create -volname "Candle Installer" -srcfolder "$stage" -ov -format UDZO "$image"
hdiutil verify "$image"
