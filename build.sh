#!/bin/bash
set -eu
cd "$(dirname "$0")"
mkdir -p build
./Scripts/bake-scroll.sh
./Scripts/bake-aquariums.sh
compile() {
    xcrun clang++ -O3 -std=c++17 -fobjc-arc -Wall -Wextra -mmacosx-version-min=13.0 \
        -framework Cocoa -framework Metal -lcompression -framework MetalKit -framework CoreGraphics \
        -framework ImageIO -framework CoreText -framework QuartzCore \
        Source/Orbit.cpp Source/Kanagawa.cpp Source/Starry.cpp Source/Sunrise.cpp Source/Ninth.cpp Source/Renderer.mm "$@"
}
if [[ "${1:-}" = gallery ]]; then
    compile Scripts/AquariumGallery.mm -ISource -o build/gallery
    build/gallery "${2:-build/Aquariums.jpg}"
    exit 0
fi
if [[ "${1:-}" = movie ]]; then
    compile Source/Movie.mm -framework AVFoundation -framework CoreMedia -framework CoreVideo -framework IOSurface -o build/movie
    exit 0
fi
if [[ "${1:-}" = preview ]]; then
    compile Source/Preview.mm -o build/preview
    exit 0
fi
mkdir -p build/Bloom.iconset
xcrun clang++ -std=c++17 -fobjc-arc -O2 -framework Cocoa -framework CoreGraphics Source/Icon.mm -o build/icon
build/icon
/usr/bin/iconutil -c icns build/Bloom.iconset -o build/Bloom.icns
app="${BLOOM_OUTPUT:-ASCII Bloom.app}/Contents"
mkdir -p "$app/MacOS" "$app/Resources"
compile Source/App.mm Source/Controls.mm -framework ServiceManagement -o "$app/MacOS/ASCIIBloom"
cp Source/Info.plist "$app/"
cp Source/{Ink,Paper,Dragons,Crane}.metal build/Dragons.scroll Assets/Kanagawa/DP130155.jpg Assets/Starry/StarryNight.jpg Assets/Starry/StarryWide.png Assets/Sunrise/Impression.jpg Assets/Inkwell/*.ink Assets/Inkwell/Pool.bin ARTWORKS.md "$app/Resources/"
if [[ -n "${BLOOM_SUNRISE_SITE:-}" ]]; then
    cp "$BLOOM_SUNRISE_SITE" "$app/Resources/SunriseSite.plist"
elif [[ -f "$app/Resources/SunriseSite.plist" ]]; then
    rm "$app/Resources/SunriseSite.plist"
fi
mkdir -p "$app/Resources/Aquariums"
cp build/Aquariums/*.lzfse "$app/Resources/Aquariums/"
cp build/Bloom.icns "$app/Resources/"
cp build/OrbitTemplate.png build/OrbitTemplate@2x.png "$app/Resources/"
cp LICENSE THIRD_PARTY_NOTICES.md "$app/Resources/"
if [[ "${BLOOM_NATIVE:-1}" == 1 ]]; then
    mkdir -p build/native
    compile Source/Preview.mm -o build/preview
    build/preview build/native/Orbit.png 576 324 1 2
    build/preview build/native/Kanagawa.png 576 324 10 3
    build/preview build/native/Starry.png 576 324 10 4
    build/preview build/native/Sunrise.png 576 324 10 5
    build/preview build/native/Inkwell.png 576 324 84 6
    build/preview build/native/Dragons.png 576 324 22.249224 7
    build/preview build/native/Crane.png 576 324 44.498447 8
    build/preview build/native/Amber.png 576 324 2.8 9
    build/preview build/native/Creek.png 576 324 3.8 10
    build/preview build/native/Garden.png 576 324 2.5 11
    build/preview build/native/Arowana.png 576 324 .4 12
    build/preview build/native/Haoliang.png 576 324 1.4 13
    Native/compile.sh "$app/Extensions/BloomOrbit.appex"
elif [[ -e "$app/Extensions/BloomOrbit.appex" ]]; then
    echo "Use a fresh BLOOM_OUTPUT for a desktop-only build." >&2
    exit 1
fi
/usr/bin/codesign --force --sign "${BLOOM_SIGN:--}" "${app%/Contents}"
/usr/bin/codesign --verify --deep --strict "${app%/Contents}"
