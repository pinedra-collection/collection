#!/bin/bash
cd "$(dirname "$0")" || exit 1
. /media/fat/pinedra/settings.sh opentie
[ "$pnd_data_ok" ] || exit 1
export LD_LIBRARY_PATH="$PWD:/media/fat/pinedra/lib"
export TIE_CRT_DEFAULT=1
export TIE_DATA="$pnd_data" TIE_USER="$pnd_data/user"
mkdir -p "$TIE_USER" || exit 1
if [ "$#" = 0 ]; then exec > /tmp/opentie.log 2>&1; fi
exec ./opentie "$@"
