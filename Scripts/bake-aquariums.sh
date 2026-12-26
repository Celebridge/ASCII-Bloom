#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")/.."
mkdir -p build
dir=build/Aquariums
stamp="$dir/route-4.lzfse"
if [[ -s "$stamp" && $(find "$dir" -type f -name '*.lzfse' | wc -l) -eq 32 ]]; then
    dirty=0
    for file in "$0" Scripts/BakeAquariums.mm Assets/Aquarium/*.js Source/{Mode.h,Density.hpp} Source/Aquarium/{Aquatic.hpp,Tank.hpp,Track.hpp,Swimming.inc,Shoal.inc}; do
        if [[ "$file" -nt "$stamp" ]]; then dirty=1; break; fi
    done
    if [[ "$dirty" == 0 ]]; then exit 0; fi
fi
work="$(mktemp -d build/land.XXXXXXXX)"
trap 'rm -rf "$work"' EXIT
mkdir "$work/data"
xcrun clang++ -std=c++17 -O3 -ISource -Wall -Wextra -ffp-contract=off -fobjc-arc \
    Scripts/BakeAquariums.mm -framework JavaScriptCore -framework Foundation -lcompression -o "$work/bake"
"$work/bake" "$work/data"
mkdir -p "$dir"
mv -f "$work/data/"*.lzfse "$dir/"
