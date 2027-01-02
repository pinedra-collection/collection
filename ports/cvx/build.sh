#!/bin/bash
# Pins the Code: Veronica X release for Pinedra Collection.
# Usage: build.sh WORKDIR. Output: WORKDIR/cvx-mister/ (run.sh, buttons.txt, osd.txt, VERSION, source.txt)
set -e
HERE=$(cd "$(dirname "$0")" && pwd)
mkdir -p "$1"
W=$(cd "$1" && pwd)
O=$W/cvx-mister
V=$(cat "$HERE/VERSION")
PKG=cvx-collection-$V.tar.gz
URL=https://github.com/gibletto/recvx-decomp/releases/download/$V/$PKG
SHA=7e4b6f1818711626b99935b66518cc84c8f579534dac171b8935a4eb96dcaf8e
if [ ! -f "$W/$PKG" ]; then
    curl -fsSL --retry 2 -m 300 -o "$W/$PKG.part" "$URL"
    echo "$SHA  $W/$PKG.part" | sha256sum -c --quiet
    mv "$W/$PKG.part" "$W/$PKG"
fi
echo "$SHA  $W/$PKG" | sha256sum -c --quiet
mkdir -p "$O"
install -m 755 "$HERE/run.sh" "$O/"
cp "$HERE/osd.txt" "$HERE/buttons.txt" "$HERE/VERSION" "$O/"
echo "$URL $SHA $(wc -c < "$W/$PKG") unpack port" > "$O/source.txt"
cat "$O/source.txt"
