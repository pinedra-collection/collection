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
SHA=08c24cc0c88758655e5a743af5e61c94ebcc997df9804d02c2bd936d9d81730c      # cvspro-mister-1.3.2.tar.gz
. "$HERE/../mvc2/fetch.sh"
