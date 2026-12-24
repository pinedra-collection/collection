#!/bin/bash
# build.sh - Under Defeat, hust's port of G.Rev's NAOMI game, for Pinedra's package as its author releases it.
# Nothing is built or carried here, as for gibletto's ports (ports/mvc2): the package's underdefeat/ names the
# MiSTer package of the release in VERSION, by its address on hust's archive.org item and the SHA-256 pinned
# below, and Pinedra Collection downloads it from there when a player installs the game and runs its setup with it.
#
#     ports/underdefeat/build.sh WORKDIR
#
# Out: WORKDIR/underdefeat-mister/ with VERSION and source.txt ("URL SHA256 SIZE"), the pin checked against the
# release: the package downloaded from the item and its SHA-256 compared, as ports/glexcess fetches its files.
# The package carries games/underdefeat/bin/underdefeat-music, which plays the game's music on its own.
set -e
HERE=$(cd "$(dirname "$0")" && pwd)
mkdir -p "$1"
W=$(cd "$1" && pwd)
V=$(cat "$HERE/VERSION")
SHA=49c87eff1f14b667be1a71fa63240b7119b5f76f8ff0579b409dfbf688ee83a6      # underdefeat-mister-0.4.tar.gz
PKG=underdefeat-mister-$V.tar.gz
URL=https://archive.org/download/underdefeat-mister/$PKG
[ -f "$W/$PKG" ] || curl -fsSL -m 300 -o "$W/$PKG" "$URL"
echo "$SHA  $W/$PKG" | sha256sum -c --quiet
O=$W/underdefeat-mister
rm -rf "$O"
mkdir -p "$O"
echo "$URL $SHA $(wc -c < "$W/$PKG")" > "$O/source.txt"
cp "$HERE/VERSION" "$O/VERSION"
cat "$O/source.txt"
