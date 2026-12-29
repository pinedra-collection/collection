#!/bin/bash
# Cannonball's install rule, on made-up files: the player's OutRun ROM set, a .zip named outrun*.zip in any case, into
# the data folder as outrun.zip; nothing else of the install folder.
set -eu
cd "$(dirname "$0")/../config"
T=$(mktemp -d "${TMPDIR:-/tmp}/cbinst.XXXXXX")
trap 'rm -rf "$T"' EXIT
${CC:-cc} -O1 -w -o "$T/insttest" tests/insttest.c tr1psx.c -lpthread
mkdir -p "$T/install" "$T/tools"
plan() { "$T/insttest" "$T" cannonball cannonball "$T/tools" "$@" > "$T/plan"; }
# another game's set: nothing to take
touch "$T/install/gwing2.zip"
plan
grep -q "plan: 0 files" "$T/plan"
# MAME's name, and Cannonball's own set
touch "$T/install/OutRun (CannonBall).zip"
plan install
grep -q "plan: 1 files" "$T/plan"
test -f "$T/cannonball/outrun.zip"
test ! -e "$T/cannonball/gwing2.zip"
rm -f "$T/cannonball/outrun.zip" "$T/install/OutRun (CannonBall).zip"
touch "$T/install/OUTRUN.ZIP"
plan install
grep -q "plan: 1 files" "$T/plan"
test -f "$T/cannonball/outrun.zip"
echo "cannonball_install: ok"
