#!/bin/bash
set -eu
cd "$(dirname "$0")/../config"
T=$(mktemp -d "${TMPDIR:-/tmp}/dfinst.XXXXXX")
trap 'rm -rf "$T"' EXIT
${CC:-cc} -O1 -w -o "$T/insttest" tests/insttest.c tr1psx.c -lpthread
${CC:-cc} -O1 -o "$T/dfcfg" tests/dfcfg.c
mkdir -p "$T"/{darkforces/user,tools,install/game/lfd}
cd "$T/install/game"
touch dark.gob Sounds.GOB textures.gob lfd/{menu,agentmnu,brief1}.lfd skip.exe
plan() { "$T/insttest" "$T" darkforces darkforces "$T/tools" "$@" > "$T/plan"; }
plan
grep -q "complete 0, missing 'SPRITES.GOB'" "$T/plan"
touch sprites.gob
plan install
grep -q "complete 1, missing ''" "$T/plan"
test -f skip.exe
cd "$T/darkforces"
for f in DARK.GOB SOUNDS.GOB SPRITES.GOB TEXTURES.GOB LFD/{MENU,AGENTMNU,BRIEF1}.LFD; do
    test -f "$f"
done
printf '[Graphics]\r\nhdmiMode=2\r\nmsaa=true\r\n' > user/settings.ini
"$T/dfcfg"
printf '[Graphics]\r\nhdmiMode=6\r\nmsaa=true\r\n' | cmp - user/settings.ini
