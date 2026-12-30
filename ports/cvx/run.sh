#!/bin/sh
# $pnd_data (settings.sh): disc image and save/
cd "$(dirname "$0")" || exit 1
PKG=$PWD
export LD_LIBRARY_PATH=/media/fat/pinedra/lib
[ -f /media/fat/pinedra/settings.sh ] && . /media/fat/pinedra/settings.sh "${PND_GAME:-cvx}"
# The game runs 30 ticks a second and sets the swap interval itself: 1 for 60 fps, 2 for 30 fps and menus
unset PND_VSYNC PND_HZ PND_VRR
D=${pnd_data:-$PKG/data}
[ "${pnd_data_ok-1}" ] || exit 1
[ -x "$PKG/port/cvx" ] || { echo "run.sh: the program is not installed ($PKG/port/cvx)"; exit 1; }
disc=
for f in "$D"/*.[iI][sS][oO] "$D"/*.[cC][uU][eE] "$D"/*.[bB][iI][nN] "$D"/*.[cC][hH][dD]; do [ -f "$f" ] && { disc=$f; break; }; done
[ -n "$disc" ] || { echo "run.sh: no disc image of Code: Veronica X (SLUS-20184), .iso, .bin or .chd, in $D"; exit 1; }
[ "${pnd_fps:-0}" = 1 ] && export PND_HUD="${PND_HUD-1}"
export PND_MSAA="${PND_MSAA-0}" PND_FRAMES_AHEAD="${PND_FRAMES_AHEAD-1}" PND_AUDIO_CORE="${PND_AUDIO_CORE-1}" PND_SCAN_HZ="${PND_SCAN_HZ-59.94}"
export CVX_DISC="$disc" CVX_VIS="$PKG/port/vis.bin" CVX_SAVE="$D/save"
mkdir -p "$CVX_SAVE" && cd "$D" || exit 1
exec "$PKG/port/cvx" "$@"
