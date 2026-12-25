#!/bin/bash
# Lumines for Pinedra Collection: the pin of the program's release.
#
#   build.sh WORKDIR     ->  WORKDIR/lumines-mister/ (run.sh, prepare.sh, main.sh, VERSION, source.txt)
#
# The program is the PSP game's own code, built for the ARM in its own repository,
# https://gitlab.com/DecompRecomp/lumines-recomp. None of it goes into Pinedra Collection's package; Pinedra Collection
# downloads the release below when a player installs the game, into pinedra/lumines/port.
set -e
HERE=$(cd "$(dirname "$0")" && pwd)
mkdir -p "$1"
W=$(cd "$1" && pwd)
O=$W/lumines-mister
V=$(cat "$HERE/VERSION")
PKG=lumines-collection-$V.tar.gz
URL=https://gitlab.com/DecompRecomp/lumines-recomp/-/releases/$V/downloads/$PKG
SHA=665a53ad6c6b0828d611153d7908292b179be20f6fc6198ca3dc77684e626ac3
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
