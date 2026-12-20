#!/bin/bash
# build.sh - Crazy Taxi, the Dreamcast game, for Pinedra's package: Pinedra's own port for the Pinedra SPEC VR2 core,
# as its repository releases it. Nothing of it is built or carried here. The program is the game's own code built
# for the ARM, which this repository does not hold and its CI could not build without the game: the package's
# crazytaxi-dc/ names the release's MiSTer package by its address and the SHA-256 pinned below, and Pinedra Collection
# downloads it from there when a player installs the game (pinedra_engine.py install) and unpacks it into
# pinedra/crazytaxi-dc itself. No setup script of the port's runs: this folder's run.sh starts the game.
#
#     ports/crazytaxi-dc/build.sh WORKDIR
#
# Out: WORKDIR/crazytaxi-dc-mister/ with run.sh, VERSION and source.txt ("URL SHA256 SIZE unpack": the last word says
# that the package is unpacked into the folder), the pin checked against the release: the package downloaded and its
# SHA-256 compared, as ports/ikaruga fetches its own. The package itself stays in WORKDIR, outside that folder.
set -e
HERE=$(cd "$(dirname "$0")" && pwd)
mkdir -p "$1"
W=$(cd "$1" && pwd)
V=$(cat "$HERE/VERSION")
SHA=0b1641bcab02d612e049d3cec9b120b94072a5773b0e835a0fbe0e7fd952497a      # crazytaxi-dc-mister-0.1.0.tar.gz
PKG=crazytaxi-dc-mister-$V.tar.gz
URL=https://gitlab.com/catallo/crazy-taxi-dreamcast-port/-/releases/v$V/downloads/$PKG
[ -f "$W/$PKG" ] || curl -fsSL -m 300 -o "$W/$PKG" "$URL"
echo "$SHA  $W/$PKG" | sha256sum -c --quiet
O=$W/crazytaxi-dc-mister
rm -rf "$O"
mkdir -p "$O"
echo "$URL $SHA $(wc -c < "$W/$PKG") unpack" > "$O/source.txt"
cp "$HERE/VERSION" "$O/VERSION"
install -m 755 "$HERE/run.sh" "$O/run.sh"
cat "$O/source.txt"
