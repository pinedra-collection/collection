#!/bin/sh
# rRootage on the Pinedra GPU (the Pinedra core loaded). The game's files (images/, sounds/ and the folders of bullet
# patterns) lie in the game's data folder (settings.sh's pnd_data, /media/fat/games/pinedra/rrootage unless Pinedra
# Collection moved it), where Pinedra Collection's Get the game puts them, and the scores (rr.prf) beside them.
cd "$(dirname "$0")" || { echo "rRootage: its program folder can't be opened" >&2; exit 1; }
PKG=$PWD
export LD_LIBRARY_PATH=/media/fat/pinedra/lib
[ -f /media/fat/pinedra/settings.sh ] && . /media/fat/pinedra/settings.sh "${PND_GAME:-rrootage}"
D=${pnd_data:-/media/fat/games/pinedra/rrootage}
[ "${pnd_data_ok-1}" ] || { echo "rRootage: the drive with $D is not there" >&2; exit 1; }
# every folder the game reads: it would end without a word on a missing one
for d in images sounds normal reversible morph simple morph_heavy psy; do
    [ -d "$D/$d" ] || { echo "rRootage: no $d/ in $D (Pinedra Collection's Get the game)" >&2; exit 1; }
done
export RROOTAGE_PREF="$D/rr.prf"
export PND_MODE="${PND_MODE:-${pnd_w:-640}x${pnd_h:-480}}"
# Pinedra Collection's Show FPS: the driver's counter (the game has none)
[ "${pnd_fps:-0}" = 1 ] && export PND_HUD="${PND_HUD-1}"
# the program reads its files from the folder it starts in
cd "$D" || { echo "rRootage: $D can't be opened" >&2; exit 1; }
exec "$PKG/rrootage" -fullscreen "$@"
