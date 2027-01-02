#!/bin/sh
# prepare.sh - Blood from the One Unit Whole Blood CD: the game's files taken out of the CD's installer archive
# (DATA.Z, InstallShield 3), where they are not there yet. Pinedra Collection runs it right after it has installed
# the game's files and its program (pinedra_engine.py, which shows the lines below as its progress), so that no
# start of the game has to; run.sh runs it for a folder filled by hand. A folder with BLOOD.RFF (GOG's files, or a
# PC installation's) has nothing to make.
#
# The work is dataz.py's, beside this script: BLOOD.RFF, SOUNDS.RFF, GUI.RFF, SURFACE.DAT, BLOOD.INI and the art
# files into the data folder, and Cryptic Passage's files into cryptic/ where the archive has them, each under its
# name in capitals. About 40 MB; Python alone does it, which takes the MiSTer some minutes. DATA.Z stays where it
# is. BLOOD.RFF must be version 1.21's (9,570,681 bytes): another's is taken away again and told.
# First a line "expect N", the lines to come; a line that says what is wrong is the last one, and the status is 1.
cd "$(dirname "$0")"
[ -f /media/fat/pinedra/settings.sh ] && . /media/fat/pinedra/settings.sh blood
PKG=$PWD
D=${pnd_data:-$PWD/data}
[ "${pnd_data_ok-1}" ] || exit 0
Z=
for z in "$D/DATA.Z" "$D/data.z" "$D/Data.z"; do [ -f "$z" ] && Z=$z && break; done
if [ -f "$D/BLOOD.RFF" ] || [ -f "$D/blood.rff" ] || [ -z "$Z" ] || [ ! -f "$PKG/dataz.py" ]; then
    echo "expect 0"
    exit 0
fi
GAME="BLOOD.RFF SOUNDS.RFF GUI.RFF SURFACE.DAT BLOOD.INI TILES0[01][0-9].ART"
ADDON="CRYPTIC.INI CP*.MAP CPART07.AR_ CPART15.AR_ CRYPTIC.SMK CRYPTIC.WAV"
set -f
n=$(python3 "$PKG/dataz.py" lines "$Z" $GAME) || { echo "$n"; exit 1; }
m=$(python3 "$PKG/dataz.py" lines "$Z" $ADDON) || m=0
echo "expect $((n + m))"
python3 "$PKG/dataz.py" extract "$Z" "$D" $GAME 2>&1 || exit 1
if [ "$m" != 0 ]; then
    python3 "$PKG/dataz.py" extract "$Z" "$D/cryptic" $ADDON 2>&1 || exit 1
fi
set +f
if [ ! -f "$D/BLOOD.RFF" ]; then
    echo "DATA.Z has no BLOOD.RFF: it is not the One Unit Whole Blood CD's"
    exit 1
fi
if [ "$(wc -c < "$D/BLOOD.RFF")" != 9570681 ]; then
    rm -f "$D/BLOOD.RFF"
    echo "DATA.Z holds another version of Blood: version 1.21 (One Unit Whole Blood) is needed"
    exit 1
fi
exit 0
