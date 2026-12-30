#!/bin/bash
set -eu
cd "$(dirname "$0")/../config"
T=$(mktemp -d "${TMPDIR:-/tmp}/openxw.XXXXXX")
trap 'rm -rf "$T"' EXIT
${CC:-cc} -O1 -w -o "$T/insttest" tests/insttest.c tr1psx.c -lpthread
${CC:-cc} -O1 -o "$T/test_config" ../openxw/test_config.c
cat > "$T/versions.c" <<'EOF'
#include <stddef.h>
#include "install.h"
#include <stdio.h>
int main(int argc, char **argv) { unsigned m = 9; int n = install_editions("openxw", argv[1], &m); printf("%u\n", n == 3 ? m : 99); }
EOF
${CC:-cc} -O1 -w -I. -o "$T/versions" "$T/versions.c" install.c tr1psx.c -lpthread
versions() { test "$("$T/versions" "$T/openxw")" = "$1"; }
mkdir -p "$T"/{tools,openxw/{1994,1998/IVFiles,user},install/other,install/1994/{Resource,cp,mission,classic}}
cd "$T/openxw"
"$T/test_config"
touch 1998/IVFiles/XWING.OPT
versions 0
cd "$T/install/1994"
touch Resource/{mainmenu,blast,sfx,speech,xwing,species,adlib,roland,gmidi,lgmusic,tlmusic,inmusic,missions,intro}.lfd
touch Resource/bwing.cft cp/{xwing,ywing,awing,bwing}{p.pnl,.int} cp/{parts,camerap}.pnl cp/{camera,film}.lfd
touch tiny.fnt micro.fnt vga.pac mission/test.xwi classic/test.xwi ../other/unused.xid
plan() { "$T/insttest" "$T" openxw openxw "$T/tools" "$@" > "$T/plan"; }
mv cp/bwing.int "$T/held"
plan
grep -q "complete 0, missing '1994/CP/BWING.INT'" "$T/plan" || { cat "$T/plan"; exit 1; }
mv "$T/held" cp/bwing.int
plan install
grep -q "complete 1, missing ''" "$T/plan"
test -f "$T/openxw/1994/RESOURCE/INTRO.LFD"
test -f "$T/openxw/1994/CP/BWING.INT"
test -f "$T/openxw/1994/CLASSIC/TEST.XWI"
test ! -e "$T/openxw/UNUSED.XID"

versions 2
# Floppy resources with the same names land alongside the CD, never on top.
cp -R "$T/openxw/1994" "$T/install/1993"
echo floppy > "$T/install/1993/RESOURCE/INTRO.LFD"
touch "$T/install/1993/"{RESOURCE/bmission.lfd,tour5.xid,TOPACE.PLT}
plan
grep -q "complete 0, missing '1993/SHIP1.XID" "$T/plan"
grep -q "1993/TOUR3.XID" "$T/plan"
touch "$T/install/1993/"{SHIP{1..4},TOUR{1..3}}.XID
plan install
versions 6
mkdir -p "$T/install/1998/"{IVFiles,"X-Wing Data"/{RESOURCE,MISSION,CLASSIC,CP640},XWINGCD/{MUSIC,TALK/ACKBAR}}
cd "$T/install/1998"
touch IVFiles/{xwing.opt,spec640.lst} "X-Wing Data"/{tiny.fnt,ship1.xid,vga.pac,CP640/xwingp.pnl,RESOURCE/mainmenu.lfd,MISSION/m.xwi,CLASSIC/c.xwi}
touch XWINGCD/{MUSIC/mainmenu.wav,TALK/ACKBAR/ackbar.p02}
plan
grep -q "complete 0, missing '1998/IVFiles/SPEC320.LST" "$T/plan"
touch IVFiles/{spec,spec2,spec3,dstar}{320,640}.lst
plan
grep -q '1998/X-Wing Data/CP640/YWINGP.PNL' "$T/plan"
touch "X-Wing Data"/{CP640/{ywingp,awingp,bwingp,parts}.pnl,RESOURCE/{xwing,blast}.lfd}
mv XWINGCD/MUSIC/mainmenu.wav "$T/held"
plan
grep -q "complete 0, missing '1998/XWINGCD/MUSIC/MAINMENU.WAV'" "$T/plan"
mv "$T/held" XWINGCD/MUSIC/mainmenu.wav

# The Windows GOG setup lacks the 1998 wrapper.
echo '1 XWINGCD/X-WING DATA/RESOURCE/MAINMENU.LFD' > "$T/list"
find . -type f -printf '1 %P\n' >> "$T/list"
cat > "$T/tools/innoextract" <<'EOF'
#!/bin/sh
case "$*" in
    *setup_other.exe*) echo '1 IVFiles/UNRELATED.OPT' ;;
    *) cat "$(dirname "$0")/../list" ;;
esac
EOF
chmod +x "$T/tools/innoextract"
cd "$T"
mv install/1998 extracted
touch install/setup_xwing.exe install/setup_other.exe
plan
grep -q "complete 1, missing '', setups 1" plan
if grep -q UNRELATED.OPT plan; then exit 1; fi
grep -q "/openxw/1998/X-Wing Data/CP640/YWINGP.PNL" plan
grep -qi '^  X-Wing Data/RESOURCE/mainmenu.lfd -> /openxw/1998/X-Wing Data/RESOURCE/MAINMENU.LFD' plan
grep -q 'XWINGCD/X-WING DATA/RESOURCE/MAINMENU.LFD -> /openxw/1998/XWINGCD/' plan
mv install/setup_xwing.exe .
mv extracted install/1998
plan install
versions 7
mv openxw/1998/IVFiles/DSTAR640.LST install/1998/IVFiles/
versions 6
plan install
versions 7
grep -q "complete 1, missing ''" "$T/plan"
grep -q floppy "$T/openxw/1993/RESOURCE/INTRO.LFD"
test ! -s "$T/openxw/1994/RESOURCE/INTRO.LFD"
test ! -e "$T/openxw/1993/TOPACE.PLT"
test -f "$T/openxw/1998/IVFiles/XWING.OPT"
test -f "$T/openxw/1998/X-Wing Data/CP640/XWINGP.PNL"
# A random GOG disc is not enough. Accept the tested 1994 image on its own.
cd "$T"
if [ -d install ]; then mv install folders; fi
mv openxw installed
mkdir -p install/1994 openxw
touch install/1994/game.gog
plan
grep -q "complete 0" plan
mv install/1994/game.gog install/
truncate -s 89526528 install/game.gog
plan install
versions 2
grep -q "complete 1, missing ''" plan
grep -q "/openxw/1994/game.gog" plan
