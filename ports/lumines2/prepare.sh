#!/bin/sh
# Lumines II after an install or an update: the MiSTer main program with the game's unlocks on the OSD (main.sh). The game's
# files need no step of their own.
cd "$(dirname "$0")" || exit 1
sh ./main.sh || exit 1
echo "expect 0"
