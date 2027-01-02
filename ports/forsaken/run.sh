#!/bin/bash
# Run from a private directory so the writable data drive can be FAT and
# read-only Lua scripts always come from the installed engine package.
cd "$(dirname "$0")" || exit 1
pkg=$PWD
export LD_LIBRARY_PATH=/media/fat/pinedra/lib
. /media/fat/pinedra/settings.sh forsaken
[ "${pnd_data_ok-1}" ] && [ -n "$pnd_data" ] || exit 1
set -e
# Also handle an interrupted preparation or files staged before an update.
if [ ! -f "$pnd_data/data/levels/mission.dat" ] && [ -d "$pnd_data/incoming" ]; then
    sh "$pkg/prepare.sh"
fi
for path in levels/mission.dat levels/battle.dat textures models; do
    [ -e "$pnd_data/data/$path" ] || { echo "Missing data/$path. Reinstall the complete forsaken-us folder." >&2; exit 1; }
done
work=$(mktemp -d /tmp/forsaken.XXXXXX)
trap 'rm -rf "$work"' EXIT
cd "$work"
ln -s "$pkg/scripts" scripts
ln -s "$pnd_data/data" data
for d in configs pilots savegame logs; do
    mkdir -p "$pnd_data/$d"
    ln -s "$pnd_data/$d" "$d"
done
# Before the player picks a pilot, GetDefaultPilot uses ./player.txt.
# Keep that first save in the same place as subsequent named pilots.
ln -s "$pnd_data/pilots/player.txt" player.txt
unset PND_PAD_KEYS PND_PAD_MOUSE
"$pkg/projectx" -fullscreen -mode:640:480 -VSync "$@"
