#!/bin/sh
# Torus Trooper on the Pinedra GPU (the Pinedra core loaded). The game's files lie in the game's data folder
# (settings.sh's pnd_data, /media/fat/games/pinedra/torustrooper unless Pinedra Collection moved it), where Pinedra
# Collection's Get the game puts them, and the scores (tt.prf) and the last replay (replay/) beside them.
cd "$(dirname "$0")" || { echo "Torus Trooper: its program folder can't be opened" >&2; exit 1; }
PKG=$PWD
export LD_LIBRARY_PATH=/media/fat/pinedra/lib
[ -f /media/fat/pinedra/settings.sh ] && . /media/fat/pinedra/settings.sh "${PND_GAME:-torustrooper}"
D=${pnd_data:-/media/fat/games/pinedra/torustrooper}
[ "${pnd_data_ok-1}" ] || { echo "Torus Trooper: the drive with $D is not there" >&2; exit 1; }
# one file of each folder: a folder alone may be an empty one
for f in barrage/basic/straight.xml images/title.bmp sounds/chunks/boss_dest.wav sounds/musics/tt1.ogg; do
    [ -s "$D/$f" ] || { echo "Torus Trooper: no $f in $D (Pinedra Collection's Get the game)" >&2; exit 1; }
done
mkdir -p "$D/replay" || { echo "Torus Trooper: $D can't be written" >&2; exit 1; }
export TORUS_TROOPER_DATA="$D"
export PND_MODE="${PND_MODE:-${pnd_w:-640}x${pnd_h:-480}}"
# Pinedra Collection's Show FPS: the driver's counter (the game has none)
[ "${pnd_fps:-0}" = 1 ] && export PND_HUD="${PND_HUD-1}"
# the program reads its files from the folder it starts in
cd "$D" || { echo "Torus Trooper: $D can't be opened" >&2; exit 1; }
exec "$PKG/torustrooper" "$@"
