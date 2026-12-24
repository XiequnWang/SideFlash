#!/bin/sh
set -eu
cd "$(dirname "$0")/.."
suite="CoreTests DisplayTests RouteTests RecoveryTests ScenarioTests ConfigTests WirelessTests MetricsTests MenuTests PanelTests QuitTests"
case "${1-}" in
    ""|--usb) ;;
    --windows) suite=WindowTests ;;
    *) echo 'Usage: sh Tests/run.sh [--usb|--windows]' >&2; exit 2 ;;
esac
build="$(mktemp -d)"
for test in $suite; do
    clang -Wall -Werror -O2 -fobjc-arc -I. -framework ServiceManagement -framework ColorSync -framework Carbon -framework AppKit -framework CoreGraphics -framework QuartzCore -framework IOKit -framework Foundation "Tests/$test.m" -o "$build/$test"
    "$build/$test" "$@"
done
