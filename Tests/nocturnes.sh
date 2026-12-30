#!/bin/bash
set -eu
cd "$(dirname "$0")/.."
./Scripts/bake-train.sh
xcrun clang++ -std=c++17 -O3 -fobjc-arc -ISource -DBLOOM_NIGHT_TEST -Wall -Wextra -mmacosx-version-min=13.0 \
    -framework Cocoa -framework Metal -lcompression -framework MetalKit -framework CoreGraphics \
    -framework ImageIO -framework CoreText -framework QuartzCore \
    Source/Orbit.cpp Source/Kanagawa.cpp Source/Starry.cpp Source/Sunrise.cpp \
    Source/Ninth.cpp Source/Renderer.mm Tests/NocturneTests.mm -o build/check-nocturnes
build/check-nocturnes
