#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")/.."

mkdir -p build/optics/varietytest build/Studio
work="$(mktemp -d build/optics/varietytest/portraits.XXXXXXXX)"
trap 'rm -rf "$work"' EXIT
mkdir "$work/output"

xcrun clang++ -std=c++17 -O3 -ISource -Wall -Wextra -ffp-contract=off -fobjc-arc \
    Scripts/BakePortraits.mm -framework Foundation -framework CoreGraphics -framework CoreText \
    -framework ImageIO -o "$work/bake"
"$work/bake" "$work/output"
mv -f "$work/output/"fish-*.png build/Studio/
