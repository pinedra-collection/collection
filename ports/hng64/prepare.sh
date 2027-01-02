#!/bin/sh
# prepare.sh SET - Started by a Hyper Neo Geo 64 game's prepare.sh, in that game's folder: what the program reads, made once from
# the player's ROM set in the data folder. The first line is "expect N", the number of lines to come. Status 1: the last
# line says why.
[ -f /media/fat/pinedra/settings.sh ] && . /media/fat/pinedra/settings.sh "${PND_GAME:-${PWD##*/}}"
D=${pnd_data:-$PWD/data}
[ "${pnd_data_ok-1}" ] || { echo "prepare.sh: no data folder $D"; exit 1; }
exec python3 "$(dirname "$0")/roms.py" "$1" "$D"
