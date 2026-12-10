#!/bin/bash
# build.sh - Ikaruga, hust's port of Treasure's NAOMI game, for Pinedra's package as its author releases it.
# Nothing is built or carried here, as for gibletto's ports (ports/mvc2): the package's ikaruga/ names the
# MiSTer package of the release in VERSION, by its address on hust's GitHub and the SHA-256 pinned below,
# and Pinedra Collection downloads it from there when a player installs the game and runs its setup with it.
#
#     ports/ikaruga/build.sh WORKDIR
#
# Out: WORKDIR/ikaruga-mister/ with VERSION and source.txt ("URL SHA256 SIZE"), the pin checked against the
# release (ports/mvc2/fetch.sh). The package is ikaruga-mister-VERSION.tar.gz, its tag the version alone from 0.2.2
# on, as gibletto's (0.2.1's was v0.2.1). From 0.2.2 it carries games/ikaruga/bin/ikaruga-music for the Music Player.
set -e
HERE=$(cd "$(dirname "$0")" && pwd)
mkdir -p "$1"
W=$(cd "$1" && pwd)
NAME=ikaruga REPO=hellothere96/ikaruga-mister
V=$(cat "$HERE/VERSION")
SHA=6a471b68b87e91c2bbe758569cea4310fcfecc55990d04d85b235474c7aedc86      # ikaruga-mister-0.2.2.tar.gz
. "$HERE/../mvc2/fetch.sh"
