#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")/.."
# Shared by the desktop library and the system wallpaper picker.
mkdir -p build/native
build/preview build/native/Orbit.png 576 324 1 2
build/preview build/native/Kanagawa.png 576 324 10 3
build/preview build/native/Starry.png 576 324 10 4
build/preview build/native/Sunrise.png 576 324 10 5
build/preview build/native/Inkwell.png 576 324 84 6
build/preview build/native/Dragons.png 576 324 22.249224 7
build/preview build/native/Crane.png 576 324 44.498447 8
build/preview build/native/Amber.png 576 324 2.8 9
build/preview build/native/Creek.png 576 324 3.8 10
build/preview build/native/Garden.png 576 324 2.5 11
build/preview build/native/Arowana.png 576 324 .4 12
build/preview build/native/Haoliang.png 576 324 1.4 13
build/preview build/native/Studio.png 576 324 2.3 14
build/preview build/native/Train.png 576 324 0 16
