#!/bin/sh
# PARSEC47 on the Pinedra GPU (the Pinedra core loaded). The game's files lie in the game's data folder (settings.sh's
# pnd_data, /media/fat/games/pinedra/parsec47 unless Pinedra Collection moved it), where Pinedra Collection's Get the
# game puts them, and the scores (p47.prf) beside them.
cd "$(dirname "$0")" || { echo "PARSEC47: its program folder can't be opened" >&2; exit 1; }
PKG=$PWD
export LD_LIBRARY_PATH=/media/fat/pinedra/lib
[ -f /media/fat/pinedra/settings.sh ] && . /media/fat/pinedra/settings.sh "${PND_GAME:-parsec47}"
D=${pnd_data:-/media/fat/games/pinedra/parsec47}
[ "${pnd_data_ok-1}" ] || { echo "PARSEC47: the drive with $D is not there" >&2; exit 1; }
# one file of each folder: a folder alone may be an empty one
for f in images/title.bmp sounds/bossdst.wav large/57way.xml largemove/down.xml middle/2round.xml \
    middlebackmove/up.xml middlemove/back.xml middlesub/shot.xml middlesub_lock/shot.xml morph/248shot.xml \
    morph_lock/248shot.xml small/shot.xml small_lock/shot.xml smallmove/248shot.xml \
    smallsidemove/3waychase.xml; do
    [ -s "$D/$f" ] || { echo "PARSEC47: no $f in $D (Pinedra Collection's Get the game)" >&2; exit 1; }
done
export PARSEC47_PREF="$D/p47.prf"
export PND_MODE="${PND_MODE:-${pnd_w:-640}x${pnd_h:-480}}"
# Pinedra Collection's Show FPS: the driver's counter (the game has none)
[ "${pnd_fps:-0}" = 1 ] && export PND_HUD="${PND_HUD-1}"
# the program reads its files from the folder it starts in
cd "$D" || { echo "PARSEC47: $D can't be opened" >&2; exit 1; }
exec "$PKG/parsec47" "$@"
