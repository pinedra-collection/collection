#!/bin/bash
# build.sh - Ikaruga, hust's port of Treasure's NAOMI game, for Pinedra's package as its author releases it.
# Nothing is built or carried here, as for gibletto's ports (ports/mvc2): the package's ikaruga/ names the
# MiSTer package of the release in VERSION, by its address on hust's archive.org item and the SHA-256 pinned
# below, and Pinedra Collection downloads it from there when a player installs the game and runs its setup with it.
#
#     ports/ikaruga/build.sh WORKDIR
#
# Out: WORKDIR/ikaruga-mister/ with VERSION and source.txt ("URL SHA256 SIZE"), the pin checked against the
# release: the package downloaded from the item and its SHA-256 compared, as ports/glexcess fetches its files.
# From 0.2.2 the package carries games/ikaruga/bin/ikaruga-music for the Music Player.
set -e
HERE=$(cd "$(dirname "$0")" && pwd)
mkdir -p "$1"
W=$(cd "$1" && pwd)
V=$(cat "$HERE/VERSION")
SHA=0bbd5ea4c7f56b76fee7021d590fd26f83db778bcc5d6480f9d22917f20d813c      # ikaruga-mister-0.5.tar.gz
PKG=ikaruga-mister-$V.tar.gz
URL=https://archive.org/download/ikaruga-mister/$PKG
[ -f "$W/$PKG" ] || curl -fsSL -m 300 -o "$W/$PKG" "$URL"
echo "$SHA  $W/$PKG" | sha256sum -c --quiet
O=$W/ikaruga-mister
rm -rf "$O"
mkdir -p "$O"
echo "$URL $SHA $(wc -c < "$W/$PKG")" > "$O/source.txt"
cp "$HERE/VERSION" "$O/VERSION"
cat "$O/source.txt"
