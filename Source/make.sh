#!/bin/sh
set -eu
src="$(cd "$(dirname "$0")" && pwd)"
target="$PWD/SideFlash.app"
if test -e "$target"; then echo "请在不含同名应用的目录中构建。"; exit 1; fi
out="$target/Contents"
tmp="$(mktemp -d)"
mkdir -p "$out/MacOS" "$out/Helpers" "$out/Resources/Source" "$tmp/Pad.iconset"
if test -f "$src/../LICENSE"; then cp "$src/../LICENSE" "$out/Resources/LICENSE"; fi
cd "$tmp"
cp "$src/Info.plist" "$out/"
cp "$src"/*.h "$src"/*.m "$src/Info.plist" "$src/make.sh" "$out/Resources/Source/"
for lang in en zh-Hans; do
    cp -R "$src/$lang.lproj" "$out/Resources/"
    cp -R "$src/$lang.lproj" "$out/Resources/Source/"
done
for part in Icon Driver Switch FrameProbe; do
    clang -Wall -O2 -mmacosx-version-min=14.0 -framework Carbon -framework ServiceManagement -framework ColorSync -fobjc-arc -framework AppKit -framework CoreGraphics -framework QuartzCore -framework IOKit -framework Foundation "$src/$part.m" -o "$part"
done
./Icon
iconutil -c icns Pad.iconset -o "$out/Resources/Pad.icns"
cp Switch "$out/MacOS/PadSwitch"
cp Driver "$out/Helpers/PadDriver"
cp FrameProbe "$out/Helpers/FrameProbe"
codesign -s - -f --identifier local.sidecar.refreshswitch.frameprobe "$out/Helpers/FrameProbe"
codesign -s - -f --identifier local.sidecar.refreshswitch.driver "$out/Helpers/PadDriver"
codesign -s - -f "$target"
plutil -lint "$out/Info.plist"
codesign --verify --deep --strict --verbose=2 "$target"
du -sh "$target"
