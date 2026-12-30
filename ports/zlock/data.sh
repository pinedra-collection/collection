#!/bin/bash
# Package the unchanged files from a local M-HT clone, independently of the ARM build.
set -euo pipefail
here=$(cd "$(dirname "$0")" && pwd)
src=$(cd "${1:?pass the path to the upstream checkout}" && pwd)
pin=$(awk '$1 == "checkout" && $2 == "zlock-src" {print $4}' "$here/build.sh")
[[ $pin =~ ^[0-9a-f]{40}$ ]]
out="$PWD/zlock-data-${pin:0:8}-v1.zip"
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
mkdir "$tmp/data"
git -C "$src" archive "$pin" '*.xml' '*.bmp' '*.wav' '*.ogg' attract01.dat readme.txt readme_e.txt | tar -xf - -C "$tmp/data"
cp "$here/LICENSE-Z-LOCK.txt" "$tmp/data/"
(
    cd "$tmp"
    export TZ=UTC LC_ALL=C
    find . -type f -exec touch -t 200001010000 {} +
    find . -type f -exec chmod 644 {} +
    find data -type f -printf '%p\n' | sort | zip -q -0 -X data.zip -@
)
mv "$tmp/data.zip" "$out"
sha256sum "$out"
