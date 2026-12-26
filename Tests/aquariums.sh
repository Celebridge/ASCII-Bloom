#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")/.."
./Scripts/bake-aquariums.sh
xcrun clang++ -std=c++17 -O3 -fobjc-arc -ISource -Wall -Wextra -mmacosx-version-min=13.0 \
    -framework Cocoa -framework Metal -lcompression -framework MetalKit -framework CoreGraphics \
    -framework ImageIO -framework CoreText -framework QuartzCore \
    Source/Orbit.cpp Source/Kanagawa.cpp Source/Starry.cpp Source/Sunrise.cpp \
    Source/Ninth.cpp Source/Renderer.mm Tests/AquariumTests.mm -o build/check-aquariums
build/check-aquariums
