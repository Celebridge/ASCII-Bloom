#!/bin/bash
set -eu
cd "$(dirname "$0")"
./Scripts/bake-train.sh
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
compile Source/App.mm Source/Controls.mm Source/Studio.mm -framework ServiceManagement -o "$app/MacOS/ASCIIBloom"
cp Source/Info.plist "$app/"
cp Source/{Ink,Paper,Dragons,Crane,Nocturne,Train}.metal build/TrainCabin.rgba build/Dragons.scroll Assets/Kanagawa/DP130155.jpg Assets/Starry/StarryNight.jpg Assets/Starry/StarryWide.png Assets/Sunrise/Impression.jpg Assets/Inkwell/*.ink Assets/Inkwell/Pool.bin ARTWORKS.md "$app/Resources/"
if [[ -n "${BLOOM_SUNRISE_SITE:-}" ]]; then
    cp "$BLOOM_SUNRISE_SITE" "$app/Resources/SunriseSite.plist"
elif [[ -f "$app/Resources/SunriseSite.plist" ]]; then
    rm "$app/Resources/SunriseSite.plist"
fi
mkdir -p "$app/Resources/Aquariums"
cp build/Aquariums/*.lzfse "$app/Resources/Aquariums/"
./Scripts/bake-portraits.sh
mkdir -p "$app/Resources/Studio"
compile Source/Preview.mm -o build/preview
for design in {0..21}; do
    BLOOM_HABITAT="$design" BLOOM_EMPTY=1 build/preview "build/Studio/tank-$design.png" 384 216 1.4 14
done
cp build/Studio/{fish,tank}-*.png "$app/Resources/Studio/"
cp build/Bloom.icns "$app/Resources/"
cp build/OrbitTemplate.png build/OrbitTemplate@2x.png "$app/Resources/"
cp LICENSE THIRD_PARTY_NOTICES.md "$app/Resources/"
./Scripts/bake-gallery.sh
mkdir -p "$app/Resources/Gallery"
cp build/native/{Orbit,Kanagawa,Starry,Sunrise,Inkwell,Dragons,Crane,Amber,Creek,Garden,Arowana,Haoliang,Studio,Train}.png "$app/Resources/Gallery/"
if [[ "${BLOOM_NATIVE:-1}" == 1 ]]; then
    Native/compile.sh "$app/Extensions/BloomOrbit.appex"
elif [[ -e "$app/Extensions/BloomOrbit.appex" ]]; then
    echo "Use a fresh BLOOM_OUTPUT for a desktop-only build." >&2
    exit 1
fi
/usr/bin/codesign --force --sign "${BLOOM_SIGN:--}" "${app%/Contents}"
/usr/bin/codesign --verify --deep --strict "${app%/Contents}"
