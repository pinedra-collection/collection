#!/bin/bash
# build.sh - Marvel vs. Capcom 2, gibletto's port of the NAOMI game, for Pinedra's package as he
# releases it (Pinedra Collection 0.21.0, with his permission, his packages as they are). Nothing is
# built or carried here: the package's mvc2/ names his MiSTer package of the release in VERSION, by
# its address on his GitHub and the SHA-256 pinned below, and Pinedra Collection downloads it from
# there when a player installs the game and runs his setup with it (ports/config/README.md,
# gibletto's ports: the port is downloaded from his GitHub at the install).
#
#     ports/mvc2/build.sh WORKDIR
#
# Out: WORKDIR/mvc2-mister/ with VERSION and source.txt ("URL SHA256 SIZE"), the pin checked against
# his release (fetch.sh).
set -e
HERE=$(cd "$(dirname "$0")" && pwd)
mkdir -p "$1"
W=$(cd "$1" && pwd)
NAME=mvc2 REPO=gibletto/mvc2-naomi-dc
V=$(cat "$HERE/VERSION")
SHA=89b4c09a900f005dadca17c94a1fb61a046d2f41f6875c1892717ae553cfa4b3      # mvc2-mister-0.8.2.tar.gz
. "$HERE/../mvc2/fetch.sh"
