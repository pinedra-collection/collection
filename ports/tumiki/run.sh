#!/bin/sh
# TUMIKI Fighters on the Pinedra GPU (the Pinedra core loaded). The game's files lie in the game's data folder
# (settings.sh's pnd_data, /media/fat/games/pinedra/tumiki unless Pinedra Collection moved it), where Pinedra
# Collection's Get the game puts them, and the scores (tf.prf) beside them.
cd "$(dirname "$0")" || { echo "TUMIKI Fighters: its program folder can't be opened" >&2; exit 1; }
PKG=$PWD
export LD_LIBRARY_PATH=/media/fat/pinedra/lib
[ -f /media/fat/pinedra/settings.sh ] && . /media/fat/pinedra/settings.sh "${PND_GAME:-tumiki}"
D=${pnd_data:-/media/fat/games/pinedra/tumiki}
[ "${pnd_data_ok-1}" ] || { echo "TUMIKI Fighters: the drive with $D is not there" >&2; exit 1; }
# one file of each folder: a folder alone may be an empty one
for f in barrage/basic/3way.xml enemy/boss/b1.enm field/fld1.fld sounds/battle_over_the_junk_city.ogg stage/stg1.stg tumiki/boss/b1m.tmk; do
    [ -s "$D/$f" ] || { echo "TUMIKI Fighters: no $f in $D (Pinedra Collection's Get the game)" >&2; exit 1; }
done
export TUMIKI_PREF="$D/tf.prf"
export PND_MODE="${PND_MODE:-${pnd_w:-640}x${pnd_h:-480}}"
# Pinedra Collection's Show FPS: the driver's counter (the game has none)
[ "${pnd_fps:-0}" = 1 ] && export PND_HUD="${PND_HUD-1}"
# the program reads its files from the folder it starts in
cd "$D" || { echo "TUMIKI Fighters: $D can't be opened" >&2; exit 1; }
exec "$PKG/tumiki" "$@"
