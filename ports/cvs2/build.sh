#!/bin/bash
# build.sh - Capcom vs. SNK 2, gibletto's port of the NAOMI game, for Pinedra's package as he
# releases it (Pinedra Collection 0.21.0): as ports/mvc2/build.sh, with his cvs2 release.
#
#     ports/cvs2/build.sh WORKDIR
#
# Out: WORKDIR/cvs2-mister/ with VERSION and source.txt.
set -e
HERE=$(cd "$(dirname "$0")" && pwd)
mkdir -p "$1"
W=$(cd "$1" && pwd)
NAME=cvs2 REPO=gibletto/cvs2-naomi-dc
V=$(cat "$HERE/VERSION")
SHA=cd0eaeea017e63aeeb76f351a4c93dedc62080dae6d2a7cd7215abf4983601e0      # cvs2-mister-0.6.tar.gz
. "$HERE/../mvc2/fetch.sh"
