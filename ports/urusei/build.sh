#!/bin/bash
set -euo pipefail
here=$(cd "$(dirname "$0")" && pwd)
mkdir -p "$1"
work=$(cd "$1" && pwd)
version=$(cat "$here/VERSION")
pkg=urusei-mister-$version.tar.gz
url=https://github.com/sukoshi1507/urusei-pinedra/releases/download/v$version/$pkg
sha=39c1608e39529bf794bc0bc6b53c46e51a8cb531722e2bca4033232787e3efb5
out=$work/urusei-mister
if [ ! -f "$work/$pkg" ]; then
    curl -fsSL --retry 2 -m 300 -o "$work/$pkg.part" "$url"
    echo "$sha  $work/$pkg.part" | sha256sum -c --quiet
    mv "$work/$pkg.part" "$work/$pkg"
fi
echo "$sha  $work/$pkg" | sha256sum -c --quiet
mkdir -p "$out"
install -m 755 "$here/run.sh" "$out/"
install -m 644 "$here/VERSION" "$out/"
echo "$url $sha $(wc -c < "$work/$pkg") unpack" > "$out/source.txt"
