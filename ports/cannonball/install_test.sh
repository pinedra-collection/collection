#!/bin/bash
# Cannonball's install rule, on made-up files: the player's ROM set (a .zip named outrun*.zip) goes into the game's folder as
# outrun.zip; another game's zip stays where it is.
set -eu
cd "$(dirname "$0")/../config"
T=$(mktemp -d "${TMPDIR:-/tmp}/cbinst.XXXXXX")
trap 'rm -rf "$T"' EXIT
${CC:-cc} -O1 -w -o "$T/insttest" tests/insttest.c tr1psx.c -lpthread
mkdir -p "$T/install" "$T/tools"
plan() { "$T/insttest" "$T" "$1" "$1" "$T/tools" "${@:2}" > "$T/plan"; }
# nothing there yet
plan cannonball
grep -qF "complete 0, missing 'outrun*.zip'" "$T/plan"
# MAME's set, in any case
touch "$T/install/OutRun.ZIP"
plan cannonball install
grep -q "complete 1, missing ''" "$T/plan"
test -f "$T/cannonball/outrun.zip"
# a Cannonball set under another name
rm -rf "$T/cannonball" "$T/install"/*
touch "$T/install/outrun-revb.zip"
plan cannonball install
grep -q "complete 1, missing ''" "$T/plan"
test -f "$T/cannonball/outrun.zip"
# another game's zip is not taken for it
rm -rf "$T/cannonball" "$T/install"/*
touch "$T/install/gwing2.zip"
plan cannonball
grep -qF "complete 0, missing 'outrun*.zip'" "$T/plan"
test -f "$T/install/gwing2.zip"
echo "cannonball install: ok"
