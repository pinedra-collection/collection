#!/bin/bash
# Cannonball (the OutRun engine) for Pinedra Collection: the pin of the program's release.
#
#   build.sh WORKDIR     ->  WORKDIR/cannonball-mister/ (run.sh, prepare.sh, VERSION, source.txt)
#
# The program is Cannonball's libretro core (libretro/cannonball at a pinned commit, two patches) and lr_pnd, the
# frontend that runs it, built for the ARM in the port's own repository, https://github.com/zoharxero/cannonball-pinedra
# (its build.sh, and the patched Cannonball source in the release: Cannonball's licence asks for it). None of it goes
# into Pinedra Collection's package; Pinedra Collection downloads the release below when a player installs the game,
# into pinedra/cannonball/port. The release holds no game data.
set -e
HERE=$(cd "$(dirname "$0")" && pwd)
mkdir -p "$1"
W=$(cd "$1" && pwd)
O=$W/cannonball-mister
V=$(cat "$HERE/VERSION")
PKG=cannonball-collection-$V.tar.gz
URL=https://github.com/zoharxero/cannonball-pinedra/releases/download/v$V/$PKG
SHA=e9702941e2900d08afe81498ffe52180b1c491b3425dc8457b8cb2a42869b6c2
if [ ! -f "$W/$PKG" ]; then
    curl -fsSL --retry 2 -m 300 -o "$W/$PKG.part" "$URL"
    echo "$SHA  $W/$PKG.part" | sha256sum -c --quiet
    mv "$W/$PKG.part" "$W/$PKG"
fi
echo "$SHA  $W/$PKG" | sha256sum -c --quiet
mkdir -p "$O"
install -m 755 "$HERE/run.sh" "$HERE/prepare.sh" "$O/"
cp "$HERE/VERSION" "$O/"
echo "$URL $SHA $(wc -c < "$W/$PKG") unpack port" > "$O/source.txt"
cat "$O/source.txt"
