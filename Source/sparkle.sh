#!/bin/sh
# Usage: sh Source/sparkle.sh <private temporary build directory>
# Cache the archive only. Verify before extracting or running any tool.
set -eu
root="$(cd "$(dirname "$0")/.." && pwd)"
version=2.11.1
digest=d1ab0b72bb04127d1bc3c530a65521a69399149c772d18937e4b5a18a73ade98
file="Sparkle-$version.tar.xz"
cache="${SIDEFLASH_CACHE:-$root/build}"
mkdir -p "$cache" "$1"
verify() {
    test "$(shasum -a 256 < "$1" | cut -d ' ' -f 1)" = "$digest"
}
if ! test -f "$cache/$file" || ! verify "$cache/$file"; then
    download="$(mktemp "$cache/sparkle.XXXXXXXX")"
    trap 'rm -f "$download"' EXIT
    curl -fsSL --proto '=https' --retry 2 --max-time 180 \
        "https://github.com/sparkle-project/Sparkle/releases/download/$version/$file" -o "$download"
    verify "$download" || { echo "Sparkle checksum mismatch" >&2; exit 1; }
    mv "$download" "$cache/$file"
fi
tar -xf "$cache/$file" -C "$1" Sparkle.framework LICENSE bin
