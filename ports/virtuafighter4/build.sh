#!/bin/bash
# Virtua Fighter 4 FT for Pinedra Collection: the pin of the program's release.
#
#   build.sh WORKDIR     ->  WORKDIR/virtuafighter4-mister/ (run.sh, prepare.sh, main.sh, VERSION, source.txt)
#
# The program is built in its own repository, https://gitlab.com/DecompRecomp/vf4ft-recomp: its
# build needs the game's files. None of it goes into Pinedra Collection's package; Pinedra Collection
# downloads the release below when a player installs the game, into pinedra/virtuafighter4/port.
set -e
HERE=$(cd "$(dirname "$0")" && pwd)
mkdir -p "$1"
W=$(cd "$1" && pwd)
O=$W/virtuafighter4-mister
V=$(cat "$HERE/VERSION")
PKG=virtuafighter4-collection-$V.tar.gz
URL=https://gitlab.com/DecompRecomp/vf4ft-recomp/-/releases/$V/downloads/$PKG
SHA=288284ce52978f1428cc0df35703128e188981c5d0ee38e68bd073fe7ee577c8
if [ ! -f "$W/$PKG" ]; then
    curl -fsSL --retry 2 -m 300 -o "$W/$PKG.part" "$URL"
    echo "$SHA  $W/$PKG.part" | sha256sum -c --quiet
    mv "$W/$PKG.part" "$W/$PKG"
fi
echo "$SHA  $W/$PKG" | sha256sum -c --quiet
mkdir -p "$O"
install -m 755 "$HERE/run.sh" "$HERE/prepare.sh" "$HERE/main.sh" "$O/"
cp "$HERE/VERSION" "$O/"
echo "$URL $SHA $(wc -c < "$W/$PKG") unpack port" > "$O/source.txt"
cat "$O/source.txt"
