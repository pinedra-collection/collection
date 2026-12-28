#!/bin/sh
# Gunroar on the Pinedra GPU (the Pinedra core loaded). The game's files lie in the game's data folder (settings.sh's
# pnd_data, /media/fat/games/pinedra/gunroar unless Pinedra Collection moved it), where Pinedra Collection's Get the
# game puts them, and the scores (gr.prf) and the last replay (replay/) beside them.
cd "$(dirname "$0")" || { echo "Gunroar: its program folder can't be opened" >&2; exit 1; }
PKG=$PWD
export LD_LIBRARY_PATH=/media/fat/pinedra/lib
[ -f /media/fat/pinedra/settings.sh ] && . /media/fat/pinedra/settings.sh "${PND_GAME:-gunroar}"
D=${pnd_data:-/media/fat/games/pinedra/gunroar}
[ "${pnd_data_ok-1}" ] || { echo "Gunroar: the drive with $D is not there" >&2; exit 1; }
# one file of each folder: a folder alone may be an empty one
for f in images/title.bmp sounds/chunks/destroyed.wav; do
    [ -s "$D/$f" ] || { echo "Gunroar: no $f in $D (Pinedra Collection's Get the game)" >&2; exit 1; }
done
mkdir -p "$D/replay" || { echo "Gunroar: $D can't be written" >&2; exit 1; }
export GUNROAR_DATA="$D"
export PND_MODE="${PND_MODE:-${pnd_w:-640}x${pnd_h:-480}}"
# Pinedra Collection's Show FPS: the driver's counter (the game has none)
[ "${pnd_fps:-0}" = 1 ] && export PND_HUD="${PND_HUD-1}"
# the program reads its files from the folder it starts in
cd "$D" || { echo "Gunroar: $D can't be opened" >&2; exit 1; }
exec "$PKG/gunroar" "$@"
