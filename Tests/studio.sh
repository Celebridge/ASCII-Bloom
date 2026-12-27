#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")/.."
./Scripts/bake-aquariums.sh
xcrun clang++ -std=c++17 -ISource -Wall -Wextra -O3 -lcompression Tests/StudioTests.cpp -o build/check-studio
build/check-studio
xcrun clang++ -std=c++17 -ISource -fobjc-arc -O2 -Wall -Wextra -Wno-incomplete-implementation \
    Tests/StudioEditor.mm -framework ServiceManagement -framework Cocoa -framework QuartzCore -framework Metal -framework MetalKit -o build/check-editor
build/check-editor
xcrun clang++ -std=c++17 -ISource -O3 -Wall -Wextra -lcompression Tests/RiverLightTests.cpp -o build/check-river
build/check-river
for part in CellPacking SchoolResponse Passage ReefVolume ReefInk ReefCourse PlantMotion GlassInput FishLight FishDepth Spring; do
    xcrun clang++ -std=c++17 -ISource -Wall -Wextra -O3 -lcompression "Tests/${part}Tests.cpp" -o "build/check-$part"
    "build/check-$part"
done
