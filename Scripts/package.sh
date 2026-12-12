#!/bin/bash
# Build a drag-to-install disk image from a previously compiled bundle.
set -euo pipefail
cd "$(dirname "$0")/.."
app="${1:-ASCII Bloom.app}"
test -d "$app"
codesign --verify --deep --strict --verbose=2 "$app"
version="$(plutil -extract CFBundleShortVersionString raw "$app/Contents/Info.plist")"
arch="$(lipo -archs "$app/Contents/MacOS/ASCIIBloom" | tr ' ' '-')"
name="ASCII-Bloom-$version-$arch"
out="$PWD/Release"
mkdir -p "$out"
if [[ -e "$out/$name.dmg" ]]; then
    echo "A disk image for this version already exists in Release. Move it aside before rebuilding." >&2
    exit 1
fi
root="$(mktemp -d "${TMPDIR:-/tmp}/bloom-dmg.XXXXXXXX")"
trap 'rm -r "$root"' EXIT
mkdir "$root/payload"
ditto --norsrc --noextattr --noacl "$app" "$root/payload/ASCII Bloom.app"
ln -s /Applications "$root/payload/Applications"
cp Scripts/Install.txt "$root/payload/Install.txt"
codesign --verify --deep --strict "$root/payload/ASCII Bloom.app"
hdiutil create -quiet -volname "ASCII Bloom" -format UDZO -fs HFS+ -srcfolder "$root/payload" "$out/$name.dmg"
hdiutil verify "$out/$name.dmg"
(cd "$out"; shasum -a 256 "$name.dmg" > "$name.sha256"; shasum -a 256 -c "$name.sha256")
