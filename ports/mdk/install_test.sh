#!/bin/bash
# Synthetic files only. Exercise a nested, mixed-case install and a missing final mission.
set -eu
cd "$(dirname "$0")/../config"
T=$(mktemp -d "${TMPDIR:-/tmp}/mdkinst.XXXXXX")
trap 'rm -rf "$T"' EXIT
${CC:-cc} -O1 -w -o "$T/insttest" tests/insttest.c tr1psx.c -lpthread
${CC:-cc} -O1 -o "$T/mdkcfg" tests/mdkcfg.c
mkdir -p "$T"/{mdk/user,tools,install/game/{traverse,misc/flic,stream,fall3d}}
cd "$T/install/game"
touch traverse/{travsprt.bni,traverse.sni} stream/stream.{bni,mti}
touch fall3d/{fall3d.bni,fall3d.sni,fall3d_{1..5}.mti}
touch misc/{finish.bni,mdkfont.fti,mdksound.sni,options.bni,stats.bni,stats.mti,mdks_001.gif}
touch misc/flic/mdkend.flc misc/skip.exe
for n in {3..8}; do
    mkdir "traverse/level$n"
    touch "traverse/level$n/level$n"{.cmi,.dti,o.mto,o.sni,s.mti,s.sni} "misc/load_$n.lbb"
done
mv traverse/level8/level8o.sni "$T/held"
plan() { "$T/insttest" "$T" mdk mdk "$T/tools" "$@" > "$T/plan"; }
plan
grep -q "complete 0, missing 'LEVEL8O.SNI'" "$T/plan"
mv "$T/held" traverse/level8/level8o.sni
plan install
grep -q "complete 1, missing ''" "$T/plan"
test -f "$T/mdk/TRAVERSE/LEVEL8/LEVEL8O.SNI"
test -f "$T/mdk/MISC/FLIC/MDKEND.FLC"
test -f "$T/mdk/MISC/MDKS_001.GIF"
test -f misc/skip.exe
cd "$T/mdk"
printf 'frame_limit=30\r\nhud_scale=2' > user/settings.cfg
"$T/mdkcfg" missing
printf 'frame_limit=30\r\nexclusive_size=800x600\r\nhud_scale=2\r\n' > user/settings.cfg
"$T/mdkcfg"
printf 'frame_limit=30\r\nexclusive_size=1280x720\r\nhud_scale=2\r\n' | cmp - user/settings.cfg
