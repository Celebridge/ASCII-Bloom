#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")/.."
mkdir -p build
./Scripts/bake-sunlit.sh
dir=build/Aquariums
stamp="$dir/route-4.lzfse"
if [[ -s "$stamp" && $(find "$dir" -type f -name '*.lzfse' | wc -l) -eq 126 &&
      -s "$dir/course-8.lzfse" && -s "$dir/course-20.lzfse" && -s "$dir/course-21.lzfse" &&
      -s "$dir/plants-2.lzfse" && -s "$dir/plants-7.lzfse" && -s "$dir/plants-11.lzfse" ]]; then
    dirty=0
    for file in "$0" Scripts/BakeAquariums.mm Scripts/BakeReef.hpp Scripts/ReefHandoff.hpp Assets/Aquarium/*.js Assets/Aquarium/Cape/* Source/{Mode.h,Density.hpp} Source/Aquarium/{Aquatic.hpp,Tank.hpp,Plants.hpp,Track.hpp,ReefSpace.hpp,Swimming.inc,Shoal.inc}; do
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
