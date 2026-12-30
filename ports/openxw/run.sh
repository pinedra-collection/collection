#!/bin/bash
cd "$(dirname "$0")" || exit 1
. /media/fat/pinedra/settings.sh "${PND_GAME:-openxw}"
[ "$pnd_data_ok" ] || exit 1
export LD_LIBRARY_PATH="$PWD:/media/fat/pinedra/lib" PND_MODE=640x480
[ "${pnd_fps:-0}" = 1 ] && export PND_HUD="${PND_HUD-1}"
export XW_DATA="$pnd_data" XW_USER="$pnd_data/user"
mkdir -p "$XW_USER" || exit 1
exec ./openxw "$@"
