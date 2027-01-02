#!/bin/bash
set -eu
cd "$(dirname "$0")/../config"
T=$(mktemp -d "${TMPDIR:-/tmp}/olinst.XXXXXX")
trap 'rm -rf "$T"' EXIT
${CC:-cc} -O1 -w -o "$T/insttest" tests/insttest.c tr1psx.c -lpthread
${CC:-cc} -O1 -o "$T/test_config" ../outlaws/test_config.c
mkdir -p "$T"/{outlaws/user,tools,install/game-data/{story,media,user}}
cd "$T/install/game-data"
plan() { "$T/insttest" "$T" outlaws outlaws "$T/tools" "$@" > "$T/plan"; }
printf keep > "$T/outlaws/user/quicksave.tfe"
touch user/quicksave.tfe skip.exe unrelated.bin
truncate -s 65104 GALLERY.LVB
touch GALLERY.OBB GALLERY.INF LIGHT.WAV SMOKE.NWX BULLETHL.NWX IOIL.ITM OLWON.PCX PLAYER.ITM
plan install
grep -q "complete 0, missing 'OUTLAWS.RCS" "$T/plan"
test -f GALLERY.LVB
for level in HIDEOUT TOWN TRAIN CANYON MILL SIMMS MINER CLIFF RANCH; do
    mkdir "story/$level"
    touch "story/$level"/{WORLD.LVT,WORLD.INF,T0.PCX}
done
touch story/OUTLAWS.RCS story/DOOR1.WAV media/OUTLAWS_1_2.pcm media/IN_SHB.olv
plan install
grep -q "complete 0, missing 'OUTLAWS.RCS'" "$T/plan"
truncate -s 610 story/OUTLAWS.RCS
mv SMOKE.NWX missing
plan install
grep -q "complete 0, missing 'SMOKE.NWX'" "$T/plan"
mv missing SMOKE.NWX
plan install
grep -q "complete 1, missing ''" "$T/plan"
for f in skip.exe unrelated.bin user/quicksave.tfe; do test -f "$f"; done
cd "$T/outlaws"
for f in GALLERY.LVB IOIL.ITM LIGHT.WAV SMOKE.NWX BULLETHL.NWX OLWON.PCX PLAYER.ITM story/OUTLAWS.RCS \
         story/DOOR1.WAV story/HIDEOUT/T0.PCX story/RANCH/WORLD.INF media/OUTLAWS_1_2.pcm media/IN_SHB.olv; do
    test -f "$f"
done
test "$(cat user/quicksave.tfe)" = keep
printf '[Graphics]\r\nhdmiMode=2\r\nmsaa=true\r\n' > user/settings.ini
"$T/test_config"
printf '[Graphics]\r\nhdmiMode=6\r\nmsaa=true\r\n' | cmp - user/settings.ini
