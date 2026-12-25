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
SHA=a01e49361d61fec9a639092d0812d24a733c0551eca7e45ac5cf21bee0949450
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
