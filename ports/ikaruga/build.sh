#!/bin/bash
# build.sh - Ikaruga, hust's port of Treasure's NAOMI game, for Pinedra's package as its author releases it.
# Nothing is built or carried here, as for gibletto's ports (ports/mvc2): the package's ikaruga/ names the
# MiSTer package of the release in VERSION, by its address on hust's GitHub and the SHA-256 pinned below,
# and Pinedra Collection downloads it from there when a player installs the game and runs its setup with it.
#
#     ports/ikaruga/build.sh WORKDIR
#
# Out: WORKDIR/ikaruga-mister/ with VERSION and source.txt ("URL SHA256 SIZE"), the pin checked against the
# release (ports/mvc2/fetch.sh). 0.2.1's tag is v0.2.1 (TAG below), its package ikaruga-mister-VERSION.tar.gz;
# from 0.2.2 on the tags are the version alone, as gibletto's, and TAG goes.
set -e
HERE=$(cd "$(dirname "$0")" && pwd)
mkdir -p "$1"
W=$(cd "$1" && pwd)
NAME=ikaruga REPO=hellothere96/ikaruga-mister
V=$(cat "$HERE/VERSION")
TAG=v$V
SHA=7e2b52fdfbc876623a28bf4d962c132f1129740459e54e6638535151338b281c      # ikaruga-mister-0.2.1.tar.gz
. "$HERE/../mvc2/fetch.sh"
