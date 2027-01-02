#!/bin/bash
# build.sh - Blood, WindyCityJess's port of NBlood for the Pinedra GPU: its release's package pinned by SHA-256.
# Nothing of it is built or carried here: the program is built in the port's own repository (NBlood with Polymost on
# fixed-function OpenGL 1.x, on that repository's MiSTer library), and its release holds the program, NBlood's own
# nblood.pk3 and the licences, no game data. Pinedra Collection downloads the package from the release when a player
# installs the game (pinedra_engine.py install) and unpacks it into pinedra/blood, as Power Stone 2's
# (ports/powerstone2). No setup script of the port's runs: this folder's run.sh starts the program.
#
#     ports/blood/build.sh WORKDIR
#
# Out: WORKDIR/blood-mister/ with run.sh, cryptic.sh, prepare.sh, dataz.py, VERSION and source.txt ("URL SHA256 SIZE unpack"), the pin
# checked against the release: the package downloaded and its SHA-256 compared. The package itself stays in WORKDIR,
# outside that folder.
set -e
HERE=$(cd "$(dirname "$0")" && pwd)
mkdir -p "$1"
W=$(cd "$1" && pwd)
V=$(cat "$HERE/VERSION")
REPO=WindyCityJess/MiSTer-Boomer-Shooter-Collection
SHA=52b5b04ba198fd3e90dac04d003232dedd95ecf206e2006aa55b10fb5f87ebb4     # blood-pinedra-collection-0.1.2.tar.gz
PKG=blood-pinedra-collection-$V.tar.gz
URL=https://github.com/$REPO/releases/download/blood-pinedra-$V/$PKG
[ -f "$W/$PKG" ] || curl -fsSL -m 300 -o "$W/$PKG" "$URL"
echo "$SHA  $W/$PKG" | sha256sum -c --quiet
O=$W/blood-mister
rm -rf "$O"
mkdir -p "$O"
echo "$URL $SHA $(wc -c < "$W/$PKG") unpack" > "$O/source.txt"
cp "$HERE/VERSION" "$O/VERSION"
install -m 755 "$HERE/run.sh" "$O/run.sh"
install -m 755 "$HERE/cryptic.sh" "$O/cryptic.sh"
# the CD's way: the files out of its installer archive after the install (prepare.sh, with dataz.py's Python)
install -m 755 "$HERE/prepare.sh" "$O/prepare.sh"
install -m 644 "$HERE/dataz.py" "$O/dataz.py"
cat "$O/source.txt"
