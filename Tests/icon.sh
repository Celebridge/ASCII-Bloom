#!/bin/bash
set -eu
cd "$(dirname "$0")/.."
app="${1:-ASCII Bloom.app}/Contents"
res="$app/Resources"
codesign --verify --deep --strict "${app%/Contents}"
work="$(mktemp -d "${TMPDIR:-/tmp}/bloom-icon.XXXXXXXX")"
trap 'rm -r "$work"' EXIT
iconutil -c iconset "$res/Bloom.icns" -o "$work/proof.iconset"
for f in "$work"/proof.iconset/*.png; do
    name="$(basename "$f")"
    n="${name#icon_}"
    n="${n%%x*}"
    if [[ "$name" == *"@2x"* ]]; then n=$((n*2)); fi
    sips -g pixelWidth -g pixelHeight "$f" | awk -v n="$n" '/pixel(Width|Height):/ {if ($2 != n) exit 1}'
done
xcrun clang++ -fobjc-arc -std=c++17 -O2 -framework AppKit Tests/IconProof.mm -o "$work/proof"
mkdir -p Preview
"$work/proof" "$work/proof.iconset" "$res" Preview/Icon-sizes.png
echo "App and menu icons checked"
