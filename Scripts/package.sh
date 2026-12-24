#!/bin/sh
# Build an ad hoc signed app and a drag-to-install disk image. No notarization.
set -eu
root="$(cd "$(dirname "$0")/.." && pwd)"
version="$(/usr/libexec/PlistBuddy -c 'Print :CFBundleShortVersionString' "$root/Source/Info.plist")"
destination="$PWD/SideFlash-$version-$(uname -m).dmg"
if test -e "$destination" || test -e "$destination.sha256"; then echo "Output already exists for $destination" >&2; exit 1; fi
stage="$(mktemp -d)"
cd "$stage"
sh "$root/Source/make.sh"
# Source and the MIT license are embedded in the app. Only show the app
# and the Applications shortcut when the user opens the disk image.
test -f SideFlash.app/Contents/Resources/LICENSE
ln -s /Applications Applications
hdiutil create -quiet -volname "SideFlash $version" -srcfolder "$stage" -fs HFS+ -format UDZO "$destination"
hdiutil verify -quiet "$destination"
(cd "$(dirname "$destination")" && shasum -a 256 "$(basename "$destination")") > "$destination.sha256"
printf 'Verified %s\n' "$destination"
