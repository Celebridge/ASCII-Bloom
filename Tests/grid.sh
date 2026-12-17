#!/bin/bash
set -eu
cd "$(dirname "$0")/.."
mkdir -p build
xcrun clang++ -std=c++17 -O3 -fobjc-arc -ISource -DBLOOM_GRID_TEST -Wall -Wextra -mmacosx-version-min=13.0 \
    -framework Cocoa -framework Metal -framework MetalKit -framework CoreGraphics \
    -framework ImageIO -framework CoreText -framework QuartzCore \
    Source/Scene.cpp Source/Orbit.cpp Source/Kanagawa.cpp Source/Starry.cpp Source/Sunrise.cpp \
    Source/Ninth.cpp Source/Renderer.mm Tests/GridTests.mm -o build/check-grid
build/check-grid
