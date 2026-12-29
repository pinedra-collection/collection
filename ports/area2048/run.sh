#!/bin/sh
cd "$(dirname "$0")" || { echo "AREA2048: its program folder can't be opened" >&2; exit 1; }
PKG=$PWD
export LD_LIBRARY_PATH=/media/fat/pinedra/lib
[ -f /media/fat/pinedra/settings.sh ] && . /media/fat/pinedra/settings.sh "${PND_GAME:-area2048}"
D=${pnd_data:?Pinedra Collection settings.sh did not provide the data folder}
[ "${pnd_data_ok-1}" ] || { echo "AREA2048: the drive with $D is not there" >&2; exit 1; }
# libBulletML needs every pattern file at startup. Check the sounds and title too.
for f in title.bmp stg01.ogg stg02.ogg stg03.ogg stg04.ogg stg05.ogg boss01.ogg boss02.ogg \
    se_sdest.wav se_dmg01.wav se_explode01.wav se_explode02.wav se_explode03.wav \
    se_cursole.wav se_correct.wav se_cancel.wav se_lock_on.wav se_lock_off.wav voice04.wav \
    voice06.wav voice07.wav voice08.wav voice09.wav voice10.wav voice11.wav bullet01.xml \
    bullet02.xml bulletzako03.xml bulletzako04.xml bulletzako05.xml bulletzako06.xml \
    bulletzako07.xml bulletzako08.xml bulletmid01.xml bulletmid02.xml bulletmid03.xml \
    bulletmid04.xml bulletmid05.xml bulletboss0101.xml bulletboss0102.xml bulletboss0201.xml \
    bulletboss0202.xml bulletboss0301.xml bulletboss0302.xml bulletboss0401.xml \
    bulletboss0402.xml bulletboss0403.xml bulletboss0404.xml bulletboss0501.xml \
    bulletboss0502.xml bulletboss0503.xml bulletboss0504.xml bulletboss0505.xml \
    bulletboss0506.xml; do
    [ -f "$D/$f" ] && [ -s "$D/$f" ] || { echo "AREA2048: no $f in $D (Pinedra Collection's Get the game)" >&2; exit 1; }
done
export PND_VSYNC="${PND_VSYNC:-1}"
export PND_MODE="${PND_MODE:-${pnd_w:-640}x${pnd_h:-480}}"
case "$PND_MODE" in
    640x480|720x540|960x540) ;;
    *) PND_MODE=640x480 ;;
esac
# Pinedra Collection's Show FPS: the driver's counter (the game has none)
[ "${pnd_fps:-0}" = 1 ] && export PND_HUD="${PND_HUD-1}"
# the program reads its files from the folder it starts in
cd "$D" || { echo "AREA2048: $D can't be opened" >&2; exit 1; }
exec "$PKG/area2048" "$@"
