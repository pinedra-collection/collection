#!/bin/sh
# Sunstreak on the Pinedra GPU (the Pinedra core loaded). hd.sh starts the 640 x 360 edition through this
# script. The game's files lie in the game's data folder (settings.sh's pnd_data,
# /media/fat/games/pinedra/sunstreak unless Pinedra Collection moved it), each edition's in a folder of its own,
# sd/ and hd/, where Pinedra Collection's Get the game puts them. The scores, the settings and the ghosts lie
# beside these folders: both editions share them.
cd "$(dirname "$0")" || exit 1
PKG=$PWD
export LD_LIBRARY_PATH=/media/fat/pinedra/lib
[ -f /media/fat/pinedra/settings.sh ] && . /media/fat/pinedra/settings.sh "${PND_GAME:-sunstreak}"
D=${pnd_data:-$PWD}
[ "${pnd_data_ok-1}" ] || exit 1
case ${SUNSTREAK_EDITION:-sd} in
hd) E=hd PROG=sunstreak-hd ;;
*) E=sd PROG=sunstreak ;;
esac
for f in game.js game.dat.gz audio.dat.gz sizes.dat.gz; do
    [ -f "$D/$E/$f" ] || { echo "Sunstreak: no $E/$f in $D (Pinedra Collection's Get the game)" >&2; exit 1; }
done
export SUNSTREAK_SAVE="$D/sunstreak.json"
# the size of the screen the picture is enlarged to: Pinedra Collection's, 640 x 480 without
export PND_MODE="${PND_MODE:-${pnd_w:-640}x${pnd_h:-480}}"
# Pinedra Collection's Show FPS: the driver's counter (the game has none)
[ "${pnd_fps:-0}" = 1 ] && export PND_HUD="${PND_HUD-1}"
# the program reads its files from the folder it starts in
cd "$D/$E" || exit 1
exec "$PKG/$PROG" "$@"
