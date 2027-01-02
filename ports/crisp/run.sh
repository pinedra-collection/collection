#!/bin/sh
cd "$(dirname "$0")" || { echo "crisp: its program folder can't be opened" >&2; exit 1; }
PKG=$PWD
export LD_LIBRARY_PATH=/media/fat/pinedra/lib
[ -f /media/fat/pinedra/settings.sh ] && . /media/fat/pinedra/settings.sh "${PND_GAME:-crisp}"
D=${pnd_data:-/media/fat/games/pinedra/crisp}
[ "${pnd_data_ok-1}" ] || { echo "crisp: the drive with $D is not there" >&2; exit 1; }
[ -d "$D" ] || mkdir -p "$D" || exit 1
export PND_VSYNC="${PND_VSYNC:-1}"
export PND_MODE="${PND_MODE:-${pnd_w:-640}x${pnd_h:-480}}"
# Pinedra Collection's Show FPS: the driver's counter (the game has none)
[ "${pnd_fps:-0}" = 1 ] && export PND_HUD="${PND_HUD-1}"
# The games are built in. Only the score table lives here.
cd "$D" || { echo "crisp: $D can't be opened" >&2; exit 1; }
exec "$PKG/crisp" "$@"
