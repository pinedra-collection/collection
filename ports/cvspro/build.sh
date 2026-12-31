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
SHA=f322b16047952e486645159857548b4a284351ad09ecb786cd4a665a57442d97      # cvspro-mister-1.3.1.tar.gz
. "$HERE/../mvc2/fetch.sh"
