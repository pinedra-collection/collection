#!/bin/sh
# prepare.sh [arcade|dc] - Daytona USA: nothing has to be made, both programs read the player's files as they are. It only writes
# `prepared` into each version's folder: Pinedra Collection starts a version at once when that file is there.
cd "$(dirname "$0")"
[ -f /media/fat/pinedra/settings.sh ] && . /media/fat/pinedra/settings.sh "${PND_GAME:-daytonausa}"
D=${pnd_data:-$PWD/data}
[ "${pnd_data_ok-1}" ] || exit 0
echo "expect 0"
made() { [ -f "$D/$1/prepared" ] || : > "$D/$1/prepared"; }
if [ "$1" != arcade ] && ls "$D"/dc/disc/*.[gG][dD][iI] > /dev/null 2>&1; then made dc; fi
if [ "$1" != dc ] && [ -f "$D/arcade/daytona.zip" ]; then made arcade; fi
exit 0
