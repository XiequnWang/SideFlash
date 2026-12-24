#!/bin/sh
# Produce a local, ad hoc signed test image without installing or launching it.
set -eu
root="$(cd "$(dirname "$0")/.." && pwd)"
version="$(/usr/libexec/PlistBuddy -c 'Print :CFBundleShortVersionString' "$root/Source/Info.plist")"
destination="$PWD/SideFlash-$version-$(uname -m).dmg"
if test -e "$destination"; then echo "Already exists: $destination" >&2; exit 1; fi
stage="$(mktemp -d)"
cd "$stage"
sh "$root/Source/make.sh"
ln -s /Applications Applications
cp "$root/LICENSE" .
cp "$root/README.md" .
cp -R "$root/docs" .
cp "$root/README.zh-Hans.md" .
hdiutil create -quiet -volname "SideFlash $version" -srcfolder "$stage" -fs HFS+ -format UDZO "$destination"
hdiutil verify -quiet "$destination"
printf 'Verified %s\n' "$destination"
