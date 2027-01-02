#!/bin/sh
# prepare.sh [arcade|dc] - The House of the Dead 2: the arcade game's data, made from the player's hotd2.zip and hod2bios.zip where it is not
# there yet (the package's own make_data.py: the ROM board as one image and the memory as the BIOS leaves it). The Dreamcast game reads the disc
# image as it is. Each version's folder gets a file `prepared` last: Pinedra Collection starts a version at once when that file is there.
# First a line "expect N", the lines to come; what is wrong is the last one, and the status is 1.
cd "$(dirname "$0")"
[ -f /media/fat/pinedra/settings.sh ] && . /media/fat/pinedra/settings.sh "${PND_GAME:-hotd2}"
PKG=$PWD
D=${pnd_data:-$PWD/data}
[ "${pnd_data_ok-1}" ] || exit 0
want_a=
[ "$1" = dc ] || { [ -f "$D/arcade/hotd2.zip" ] && [ ! -f "$D/arcade/prepared" ] && [ -f "$PKG/arcade/make_data.py" ] && want_a=1; }
echo "expect $(( ${want_a:+25} + 0 ))"
if [ "$1" != arcade ] && ls "$D"/dc/disc/*.[gG][dD][iI] > /dev/null 2>&1; then [ -f "$D/dc/prepared" ] || : > "$D/dc/prepared"; fi
if [ "$want_a" ]; then
    python3 "$PKG/arcade/make_data.py" "$D/arcade/hotd2.zip" "$D/arcade" 2>&1 || { rm -f "$D"/arcade/*.new; exit 1; }
    : > "$D/arcade/prepared"
fi
exit 0
