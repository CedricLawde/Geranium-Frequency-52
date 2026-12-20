#!/bin/sh
set -eu
sh build.sh
PREVIEW=1 build/Check
dest="release/0.3.1"
mkdir -p "$dest"
for bundle in build/GF52_artefacts/Release/{AU,VST3}/Geranium*; do
    target="$dest/$(basename "$bundle")"
    ditto "$bundle" "$target"
    codesign --force --sign - "$target"
    codesign --verify --strict "$target"
done
cp README.md "$dest/"
ditto -c -k --keepParent "$dest" Geranium-Frequency-52-0.3.1-macOS.zip
