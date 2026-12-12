#!/bin/bash
set -eu
cd "$(dirname "$0")/.."
mkdir -p build
xcrun clang++ -std=c++17 -ISource -O3 -Wall -Wextra Tests/OrbitTests.cpp Source/Scene.cpp Source/Orbit.cpp -framework CoreGraphics -o build/check-orbit
build/check-orbit
xcrun clang++ -std=c++17 -ISource -O3 -Wall -Wextra Tests/PlaybackTests.cpp Source/Scene.cpp Source/Orbit.cpp -framework CoreGraphics -o build/check-playback
build/check-playback
