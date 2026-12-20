#!/bin/bash
# build.sh - Crazy Taxi, the arcade game, for Pinedra's package: Pinedra's own port for the Pinedra SPEC VR2 core,
# as its repository releases it. Nothing of it is built or carried here. The program is the game's own code built
# for the ARM, which this repository does not hold and its CI could not build without the game: the package's
# crazytaxi/ names the release's MiSTer package by its address and the SHA-256 pinned below, and Pinedra Collection
# downloads it from there when a player installs the game (pinedra_engine.py install) and unpacks it into
# pinedra/crazytaxi itself. No setup script of the port's runs: this folder's run.sh starts the game.
#
#     ports/crazytaxi/build.sh WORKDIR
#
# Out: WORKDIR/crazytaxi-mister/ with run.sh, VERSION and source.txt ("URL SHA256 SIZE unpack": the last word says
# that the package is unpacked into the folder), the pin checked against the release: the package downloaded and its
# SHA-256 compared, as ports/ikaruga fetches its own. The package itself stays in WORKDIR, outside that folder.
set -e
HERE=$(cd "$(dirname "$0")" && pwd)
mkdir -p "$1"
W=$(cd "$1" && pwd)
V=$(cat "$HERE/VERSION")
SHA=96105ce8d932835f4912dad1a77bf67c4d8929a87b1f84a327f9149dafa4f914      # crazytaxi-mister-0.1.0.tar.gz
PKG=crazytaxi-mister-$V.tar.gz
URL=https://gitlab.com/catallo/crazy-taxi-naomi-port/-/releases/v$V/downloads/$PKG
[ -f "$W/$PKG" ] || curl -fsSL -m 300 -o "$W/$PKG" "$URL"
echo "$SHA  $W/$PKG" | sha256sum -c --quiet
O=$W/crazytaxi-mister
rm -rf "$O"
mkdir -p "$O"
echo "$URL $SHA $(wc -c < "$W/$PKG") unpack" > "$O/source.txt"
cp "$HERE/VERSION" "$O/VERSION"
install -m 755 "$HERE/run.sh" "$O/run.sh"
cat "$O/source.txt"
