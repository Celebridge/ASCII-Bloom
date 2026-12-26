#!/bin/bash
# Verify the host's actual macOS wire types without changing settings or locking.
set -eu
cd "$(dirname "$0")/.."
tmp="$(mktemp -d "${TMPDIR:-/tmp}/asciibloom-test.XXXXXXXX")"
trap 'rm -rf "$tmp"' EXIT
./build.sh preview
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
build/preview build/native/Arowana.png 576 324 0.4 12
build/preview build/native/Haoliang.png 576 324 1.4 13
Native/compile.sh "$tmp/HostProbe.bundle" probe
"$tmp/HostProbe.bundle/Contents/MacOS/BloomOrbit"
