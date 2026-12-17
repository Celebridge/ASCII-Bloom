#!/bin/bash
set -eu
cd "$(dirname "$0")/.."
mkdir -p build
check_scene() {
    xcrun clang++ -std=c++17 -ISource -O3 -Wall -Wextra "Tests/${1}Tests.cpp" \
        Source/Scene.cpp Source/Orbit.cpp Source/Kanagawa.cpp Source/Starry.cpp Source/Sunrise.cpp Source/Ninth.cpp \
        -framework CoreGraphics -framework ImageIO -framework CoreFoundation -o "build/check-$2"
    "build/check-$2"
}
check_scene Starry starry
check_scene Orbit orbit
check_scene Lens lens
xcrun clang++ -std=c++17 -ISource -O3 -Wall -Wextra Tests/ProjectionTests.cpp -o build/check-projection
build/check-projection
check_scene Playback playback
check_scene Kanagawa wave

check_scene Ninth ninth
check_scene Flight flight
check_scene Sunrise sunrise
