#!/bin/sh
# Called by pinedra_engine.py after Collection has placed the player's files.
cd "$(dirname "$0")" || exit 1
if [ -f /media/fat/pinedra/settings.sh ]; then
    . /media/fat/pinedra/settings.sh forsaken
fi
[ "${pnd_data_ok-1}" ] || exit 1
D=${pnd_data:-$PWD/data}
[ ! -f "$D/data/levels/mission.dat" ] || exit 0
# Reading, 36 batches extracted, verifying, 36 batches checked, ready.
echo 'expect 75'
echo 'Reading Forsaken PC files'
exec python3 -u ./prepare-disc.py --install "$D/incoming" "$D"
