#!/bin/bash
# Exercise the desktop handoff without switching the system wallpaper.
set -eu
cd "$(dirname "$0")/.."
mkdir -p build
xcrun clang++ -O3 -std=c++17 -fobjc-arc -ISource -Wall -Wextra -mmacosx-version-min=13.0 \
    -framework Cocoa -framework Metal -lcompression -framework MetalKit -framework CoreGraphics \
    -framework ImageIO -framework CoreText -framework QuartzCore -framework ServiceManagement \
    Source/Orbit.cpp Source/Kanagawa.cpp Source/Starry.cpp Source/Sunrise.cpp Source/Ninth.cpp \
    Source/Renderer.mm Source/Controls.mm Source/Studio.mm Tests/DesktopHandoff.mm -o build/check-handoff
build/check-handoff
