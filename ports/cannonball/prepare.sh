#!/bin/sh
# prepare.sh - OutRun (Cannonball): the data folder laid out from the player's ROM zip, where that is not done yet.
# Pinedra Collection runs it right after it has installed the game's files and program (its output lines are the
# install's progress); run.sh runs it for a folder that was filled by hand. The work is port/prepare.py: it finds each
# ROM by its CRC-32 and says which one is missing or of another revision. It writes a file `prepared` last.
cd "$(dirname "$0")"
[ -f /media/fat/pinedra/settings.sh ] && . /media/fat/pinedra/settings.sh "${PND_GAME:-cannonball}"
PKG=$PWD
D=${pnd_data:-$PWD/data}
[ "${pnd_data_ok-1}" ] || exit 0
[ -f "$D/prepared" ] && { echo "expect 0"; exit 0; }
mkdir -p "$D"
python3 "$PKG/port/prepare.py" "$D" "$PKG/port/res" || exit 1
exit 0
