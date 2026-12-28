#!/bin/sh
# Noiz2sa on the Pinedra GPU (the Pinedra core loaded). The game's files lie in the game's data folder (settings.sh's
# pnd_data, /media/fat/games/pinedra/noiz2sa unless Pinedra Collection moved it), where Pinedra Collection's Get the
# game puts them, and the scores (noiz2sa.prf) beside them.
cd "$(dirname "$0")" || { echo "Noiz2sa: its program folder can't be opened" >&2; exit 1; }
PKG=$PWD
export LD_LIBRARY_PATH=/media/fat/pinedra/lib
[ -f /media/fat/pinedra/settings.sh ] && . /media/fat/pinedra/settings.sh "${PND_GAME:-noiz2sa}"
D=${pnd_data:-/media/fat/games/pinedra/noiz2sa}
[ "${pnd_data_ok-1}" ] || { echo "Noiz2sa: the drive with $D is not there" >&2; exit 1; }
for d in images sounds zako middle boss; do
    [ -d "$D/$d" ] || { echo "Noiz2sa: no $d/ in $D (Pinedra Collection's Get the game)" >&2; exit 1; }
done
export NOIZ2SA_PREF="$D/noiz2sa.prf"
export PND_MODE="${PND_MODE:-${pnd_w:-640}x${pnd_h:-480}}"
# Pinedra Collection's Show FPS: the driver's counter (the game has none)
[ "${pnd_fps:-0}" = 1 ] && export PND_HUD="${PND_HUD-1}"
# the program reads its files from the folder it starts in
cd "$D" || { echo "Noiz2sa: $D can't be opened" >&2; exit 1; }
exec "$PKG/noiz2sa" "$@"
