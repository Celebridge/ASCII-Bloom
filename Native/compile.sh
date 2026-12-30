#!/bin/bash
set -eu
cd "$(dirname "$0")/.."
./Scripts/bake-train.sh
target="$1/Contents"
mkdir -p build/native "$target/MacOS" "$target/Resources"
cp Native/Info.plist "$target/Info.plist"
cp Source/{Ink,Paper,Dragons,Crane,Nocturne,Train}.metal build/TrainCabin.rgba build/Dragons.scroll "$target/Resources/"
mkdir -p "$target/Resources/Aquariums"
cp build/Aquariums/*.lzfse "$target/Resources/Aquariums/"
cp build/native/{Orbit,Kanagawa,Starry,Sunrise,Inkwell,Dragons,Crane,Amber,Creek,Garden,Arowana,Haoliang,Studio,Train}.png Assets/Kanagawa/DP130155.jpg Assets/Starry/StarryNight.jpg Assets/Starry/StarryWide.png Assets/Sunrise/Impression.jpg Assets/Inkwell/*.ink Assets/Inkwell/Pool.bin ARTWORKS.md "$target/Resources/"
if [[ -n "${BLOOM_SUNRISE_SITE:-}" ]]; then
    cp "$BLOOM_SUNRISE_SITE" "$target/Resources/SunriseSite.plist"
elif [[ -f "$target/Resources/SunriseSite.plist" ]]; then
    rm "$target/Resources/SunriseSite.plist"
fi
sdk="$(xcrun --show-sdk-path)"
args=(-target "$(uname -m)-apple-macos15.0" -swift-version 5 -sdk "$sdk" -O -parse-as-library -application-extension -module-name BloomOrbit -import-objc-header Native/BloomWire.h)
# Some CLT installations expose two declarations of SwiftBridging. Hide the
# duplicate in this compiler invocation only, without touching the toolchain.
inc="$(xcode-select -p)/usr/include/swift"
if grep -q 'module SwiftBridging' "$inc/bridging.modulemap" 2>/dev/null && grep -q 'module SwiftBridging' "$inc/module.modulemap" 2>/dev/null; then
    : > build/native/empty.modulemap
    /usr/bin/python3 - "$inc" "$PWD/build/native" <<'PY'
import json,sys
inc,root=sys.argv[1:]
with open(root+'/overlay.json','w') as f:
    json.dump({"version":0,"roots":[{"type":"file","name":inc+"/bridging.modulemap","external-contents":root+"/empty.modulemap"}]}, f)
PY
    args+=(-Xcc -ivfsoverlay -Xcc "$PWD/build/native/overlay.json" -vfsoverlay "$PWD/build/native/overlay.json")
fi
objects=()
for i in Source/Orbit.cpp Source/Kanagawa.cpp Source/Starry.cpp Source/Sunrise.cpp Source/Ninth.cpp Source/Renderer.mm Native/Bridge.mm; do
    name="build/native/$(basename "$i").o"
    xcrun clang++ -ISource -INative -std=c++17 -Wall -Wextra -fobjc-arc -O3 -mmacosx-version-min=15.0 -c "$i" -o "$name"
    objects+=("$name")
done
if [[ "${2:-}" == probe ]]; then args+=(-D BLOOM_PROBE); else args+=(-Xlinker -e -Xlinker _NSExtensionMain); fi
xcrun swiftc "${args[@]}" Native/Provider.swift "${objects[@]}" -lc++ -framework Cocoa -framework QuartzCore -framework Metal -lcompression -framework MetalKit -framework IOSurface -framework CoreGraphics -framework CoreText -framework Security -framework ExtensionFoundation -framework ExtensionKit -o "$target/MacOS/BloomOrbit"
codesign --force --sign "${BLOOM_SIGN:--}" --entitlements Native/Extension.entitlements "${target%/Contents}"
codesign --verify --strict "${target%/Contents}"
