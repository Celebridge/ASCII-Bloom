#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")/.."
mkdir -p build
out=build/TrainCabin.rgba
if [[ -s "$out" && $(stat -f %z "$out") -eq 8519680 ]]; then
    current=1
    for file in "$0" Scripts/BakeTrain.mm Source/TrainAtlas.hpp Assets/Train/RiverBend.png; do
        if [[ ! -s "$file" || "$file" -nt "$out" ]]; then current=0;break;fi
    done
    if [[ "$current" == 1 ]]; then exit 0; fi
fi
work="$(mktemp -d build/train.XXXXXXXX)"
trap 'rm -rf "$work"' EXIT
xcrun clang++ -std=c++17 -O3 -ISource -Wall -Wextra -ffp-contract=off -fobjc-arc \
    Scripts/BakeTrain.mm -framework Foundation -framework CoreGraphics -framework ImageIO -o "$work/bake"
"$work/bake" "$out"
