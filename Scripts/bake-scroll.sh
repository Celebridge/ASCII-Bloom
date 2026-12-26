#!/bin/bash
set -eu
cd "$(dirname "$0")/.."
mkdir -p build
scan=Assets/Dragons/NineDragons.jpg
out=build/Dragons.scroll
for input in Source/Scroll.hpp Source/Mode.h Scripts/BakeScroll.cpp "$scan" "$0"; do
    if [[ ! -s "$out" || "$input" -nt "$out" ]]; then
        work="$(mktemp -d build/scroll.XXXXXXXX)"
        trap 'rm -rf "$work"' EXIT
        xcrun clang++ -std=c++17 -ISource -O2 -Wall -Wextra Scripts/BakeScroll.cpp \
            -framework CoreGraphics -framework CoreFoundation -framework ImageIO -o "$work/bake"
        "$work/bake" "$scan" "$work/data"
        mv "$work/data" "$out"
        break
    fi
done
