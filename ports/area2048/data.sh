#!/bin/bash
# Package the unchanged files from a local M-HT clone, independently of the ARM build.
set -euo pipefail
here=$(cd "$(dirname "$0")" && pwd)
src=$(cd "${1:?pass the path to the upstream checkout}" && pwd)
pin=$(awk '$1 == "checkout" && $2 == "area2048-src" {print $4}' "$here/build.sh")
[[ $pin =~ ^[0-9a-f]{40}$ ]]
out="$PWD/area2048-data-${pin:0:8}-v1.zip"
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
mkdir "$tmp/data"
git -C "$src" archive "$pin" 'a2k/*.xml' 'a2k/*.bmp' 'a2k/*.wav' 'a2k/*.ogg' 'a2k/*.txt' | tar --strip-components=1 -xf - -C "$tmp/data"
cp "$here/LICENSE-AREA2048.txt" "$tmp/data/"
(
    cd "$tmp"
    export TZ=UTC LC_ALL=C
    find . -type f -exec touch -t 200001010000 {} +
    find . -type f -exec chmod 644 {} +
    find data -type f -printf '%p\n' | sort | zip -q -0 -X data.zip -@
)
mv "$tmp/data.zip" "$out"
sha256sum "$out"
