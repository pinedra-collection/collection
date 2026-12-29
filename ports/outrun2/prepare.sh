#!/bin/sh
# prepare.sh [check] - OutRun 2: the player's disc image checked and, with the PS2 disc's image, the rest of the game made from
# it. Pinedra Collection runs it after it has installed the game's files and program and shows the lines below as its
# progress; run.sh runs it too, with "check" (the disc's image alone) unless an install was cut short.
#
# disc/: the image that ArkRetro's converter wrote. The port's prepare.py (port/ here) tells by its files that it is the
# game's and notes its data track and language in `prepared`, written last. The track is read where it is; one of
# 2352-byte sectors is written out as track03.iso.
#
# ps2/: the PS2 disc's image. What the converted disc lacks and the texts of the five languages are made from it into the
# data folder (port/extras/ps2make, about three minutes). The image stays: the game plays its music, voices and films from
# it. `made` beside it, written last, says that its files are there and from what, so that the next run does not make them
# again. An image that will not do is renamed to NAME.no.
#
# First a line "expect N", the lines to come. With status 1 the last line says what is wrong.
cd "$(dirname "$0")" || exit 1
[ -f /media/fat/pinedra/settings.sh ] && . /media/fat/pinedra/settings.sh "${PND_GAME:-outrun2}"
D=${pnd_data:-$PWD/data}
[ "${pnd_data_ok-1}" ] && [ -f port/prepare.py ] && [ -d "$D/disc" ] || { echo "expect 0"; exit 0; }
iso= made=
if [ "$1" != check ]; then
    for f in "$D"/ps2/*.[iI][sS][oO]; do [ -f "$f" ] && iso=$f; done
fi
if [ "$iso" ]; then
    made="$(md5sum < port/extras/ps2make | cut -c1-32) $(wc -c < "$iso") ${iso##*/}"
    [ -f "$D/EXTRAS.DAT" ] && [ "$(cat "$D/ps2/made" 2> /dev/null)" = "$made" ] && iso=
fi
disc=
[ -f "$D/prepared" ] || disc=1
echo "expect $((${disc:+20} + ${iso:+623} + 0))"
if [ "$disc" ]; then
    python3 port/prepare.py "$D/disc" "$D" outrun2 || exit 1
fi
[ "$iso" ] || exit 0
# the voices that EXTRAS.DAT brings are in the converted disc's language, and its files give the other languages' texts
t=$(sed -n 's/^disc=//p' "$D/prepared")
case $t in /*) ;; *) t=$D/$t ;; esac
port/extras/ps2make "$iso" "$D" "$(sed -n 's/^language=//p' "$D/prepared")" "$t" 2>&1
case $? in
0) echo "$made" > "$D/ps2/made" ;;
1) mv "$iso" "$iso.no"; exit 1 ;;
*) exit 1 ;;
esac
