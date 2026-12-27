#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")/.."
dir=build/Aquariums
mkdir -p "$dir"
stamp="$dir/grid-16-1152.lzfse"
dirty=0
for key in {12..16}; do
    for w in 432 576 720 864 1008 1152; do
        if [[ ! -s "$dir/grid-$key-$w.lzfse" ]]; then dirty=1; fi
    done
done
for asset in 12 13; do
    if [[ ! -s "$dir/plants-$asset.lzfse" ]]; then dirty=1; fi
done
for name in "$0" Scripts/BakeSunlit.mm Assets/Aquarium/Sunlit/*.hpp Source/Density.hpp Source/Aquarium/{Aquatic,Tank,Plants}.hpp; do
    if [[ "$name" -nt "$stamp" ]]; then dirty=1; fi
done
if [[ "$dirty" == 0 ]]; then exit 0; fi
work="$(mktemp -d build/day.XXXXXXXX)"
trap 'rm -rf "$work"' EXIT
mkdir "$work/data"
xcrun clang++ -std=c++17 -O3 -ISource -Wall -Wextra -ffp-contract=off -fobjc-arc \
    Scripts/BakeSunlit.mm -framework Foundation -lcompression -o "$work/bake"
"$work/bake" "$work/data"
mv -f "$work/data/"*.lzfse "$dir/"
