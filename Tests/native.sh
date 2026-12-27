#!/bin/bash
# Verify the host's actual macOS wire types without changing settings or locking.
set -eu
cd "$(dirname "$0")/.."
tmp="$(mktemp -d "${TMPDIR:-/tmp}/asciibloom-test.XXXXXXXX")"
trap 'rm -rf "$tmp"' EXIT
./build.sh preview
./Scripts/bake-gallery.sh
Native/compile.sh "$tmp/HostProbe.bundle" probe
"$tmp/HostProbe.bundle/Contents/MacOS/BloomOrbit"
