#!/bin/bash
# build.sh - Carmageddon, WindyCityJess's port of Dethrace for the Pinedra GPU: its release's package pinned by
# SHA-256. Nothing of it is built or carried here: the program is built in the port's own repository (Dethrace with
# BRender's OpenGL driver on fixed-function OpenGL 1.x, on that repository's MiSTer library), and its release holds
# the program and the licences, no game data. Pinedra Collection downloads the package from the release when a
# player installs the game (pinedra_engine.py install) and unpacks it into pinedra/carmageddon, as Power Stone 2's
# (ports/powerstone2). No setup script of the port's runs: this folder's run.sh starts the program.
#
#     ports/carmageddon/build.sh WORKDIR
#
# Out: WORKDIR/carmageddon-mister/ with run.sh, splatpack.sh, VERSION and source.txt ("URL SHA256 SIZE unpack"),
# the pin checked against the release: the package downloaded and its SHA-256 compared. The package itself stays in
# WORKDIR, outside that folder.
set -e
HERE=$(cd "$(dirname "$0")" && pwd)
mkdir -p "$1"
W=$(cd "$1" && pwd)
V=$(cat "$HERE/VERSION")
REPO=WindyCityJess/MiSTer-Boomer-Shooter-Collection
SHA=17492fd0e822e83ab089a16ea470d66710b3010b1c27de02ef4a474a8ec2abed     # carmageddon-pinedra-collection-0.1.0.tar.gz
PKG=carmageddon-pinedra-collection-$V.tar.gz
URL=https://github.com/$REPO/releases/download/carmageddon-pinedra-$V/$PKG
[ -f "$W/$PKG" ] || curl -fsSL -m 300 -o "$W/$PKG" "$URL"
echo "$SHA  $W/$PKG" | sha256sum -c --quiet
O=$W/carmageddon-mister
rm -rf "$O"
mkdir -p "$O"
echo "$URL $SHA $(wc -c < "$W/$PKG") unpack" > "$O/source.txt"
cp "$HERE/VERSION" "$O/VERSION"
install -m 755 "$HERE/run.sh" "$O/run.sh"
install -m 755 "$HERE/splatpack.sh" "$O/splatpack.sh"
cat "$O/source.txt"
