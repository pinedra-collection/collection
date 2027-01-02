#!/bin/sh
# prepare.sh [arcade|dc] - Virtual-On: the arcade version's files made from the player's vonot.zip and naomi.zip, where they are not yet.
# Pinedra Collection runs it after the install and shows the lines as its progress: first "expect N", the lines to come; a line that
# says what is wrong is the last one, and the status is 1. The Dreamcast version reads the disc image as it is.
cd "$(dirname "$0")"
[ -f /media/fat/pinedra/settings.sh ] && . /media/fat/pinedra/settings.sh "${PND_GAME:-virtualon}"
PKG=$PWD
D=${pnd_data:-$PWD/data}
[ "${pnd_data_ok-1}" ] || exit 0
# `prepared` in a version's folder: Pinedra Collection starts that version at once when it is there, else it runs this first
made() { [ -f "$D/$1/prepared" ] || : > "$D/$1/prepared"; }
if [ "$1" != arcade ] && ls "$D"/dc/disc/*.[gG][dD][iI] > /dev/null 2>&1; then made dc; fi
[ "$1" != dc ] && [ -f "$D/arcade/vonot.zip" ] || { echo "expect 0"; exit 0; }
[ -f "$D/arcade/rom.bin" ] && { made arcade; echo "expect 0"; exit 0; }
echo "expect 19"
python3 "$PKG/arcade/make_data.py" "$D/arcade" "$D/arcade" 2>&1 || exit 1
made arcade
