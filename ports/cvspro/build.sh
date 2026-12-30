#!/bin/bash
# build.sh - Capcom vs. SNK Pro, gibletto's port of the NAOMI game, for Pinedra's package as
# gibletto releases it: as ports/mvc2/build.sh, with the cvspro release.
#
#     ports/cvspro/build.sh WORKDIR
#
# Out: WORKDIR/cvspro-mister/ with VERSION and source.txt.
set -e
HERE=$(cd "$(dirname "$0")" && pwd)
mkdir -p "$1"
W=$(cd "$1" && pwd)
NAME=cvspro REPO=gibletto/cvs-naomi-dc
V=$(cat "$HERE/VERSION")
SHA=ebe3ebedd080146143e02a4228faf8cafdc8dc323bb8c032b4d8eaa593722f59      # cvspro-mister-1.3.0.tar.gz
. "$HERE/../mvc2/fetch.sh"
