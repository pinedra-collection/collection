#!/bin/sh
cd "$(dirname "$0")" || exit 1
pkg=$PWD
game=$1
shift
case "$game" in sinecircus|maztic|skizone|darumatron) ;; *) exit 1 ;; esac
export LD_LIBRARY_PATH=/media/fat/pinedra/lib
[ -f /media/fat/pinedra/settings.sh ] && . /media/fat/pinedra/settings.sh "$game"
[ "${pnd_data_ok-1}" = 1 ] || exit 1
data=${pnd_data:-/media/fat/games/pinedra/$game}
mkdir -p "$data" && cd "$data" || exit 1
export PND_MODE="${pnd_w:-640}x${pnd_h:-480}" PND_VSYNC="${PND_VSYNC:-1}"
[ "${pnd_fps:-0}" = 1 ] && export PND_HUD="${PND_HUD-1}"
exec "$pkg/petitgames" "$game" "$@"
