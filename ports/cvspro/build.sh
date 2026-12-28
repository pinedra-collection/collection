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
SHA=814be57ebccf1b0b6eaf7125ce787cc4056cbacc4b8db6c5d450ab9610ef1c1c      # cvspro-mister-1.2.0.tar.gz
. "$HERE/../mvc2/fetch.sh"
