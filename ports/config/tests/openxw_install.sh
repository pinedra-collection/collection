#!/bin/bash
set -eu
cd "$(dirname "$0")/.."
T=$(mktemp -d "${TMPDIR:-/tmp}/openxw.XXXXXX")
trap 'rm -rf "$T"' EXIT
${CC:-cc} -O1 -w -o "$T/insttest" tests/insttest.c tr1psx.c -lpthread
mkdir -p "$T"/{tools,openxw,install/other,install/1994/{Resource,cp,mission,classic}}
cd "$T/install/1994"
touch Resource/{mainmenu,blast,sfx,speech,xwing,species,adlib,roland,gmidi,lgmusic,tlmusic,inmusic,missions,intro}.lfd
touch Resource/bwing.cft cp/{xwing,ywing,awing,bwing}{p.pnl,.int} cp/{parts,camerap}.pnl cp/{camera,film}.lfd
touch tiny.fnt micro.fnt vga.pac mission/test.xwi classic/test.xwi ../other/unused.xid
plan() { "$T/insttest" "$T" openxw openxw "$T/tools" "$@" > "$T/plan"; }
mv cp/bwing.int "$T/held"
plan
grep -q "complete 0, missing 'BWING.INT'" "$T/plan" || { cat "$T/plan"; exit 1; }
mv "$T/held" cp/bwing.int
plan install
grep -q "complete 1, missing ''" "$T/plan"
test -f "$T/openxw/1994/RESOURCE/INTRO.LFD"
test -f "$T/openxw/1994/CP/BWING.INT"
test -f "$T/openxw/1994/CLASSIC/TEST.XWI"
test ! -e "$T/openxw/UNUSED.XID"

# Floppy resources with the same names land alongside the CD, never on top.
cp -R "$T/openxw/1994" "$T/install/1993"
echo floppy > "$T/install/1993/RESOURCE/INTRO.LFD"
touch "$T/install/1993/"{RESOURCE/bmission.lfd,tour5.xid,TOPACE.PLT}
mkdir -p "$T/install/1998/"{IVFiles,"X-Wing Data"/{RESOURCE,MISSION,CLASSIC,CP640},XWINGCD/{MUSIC,TALK/ACKBAR}}
cd "$T/install/1998"
touch IVFiles/{xwing.opt,spec640.lst} "X-Wing Data"/{tiny.fnt,ship1.xid,vga.pac,CP640/xwingp.pnl,RESOURCE/mainmenu.lfd,MISSION/m.xwi,CLASSIC/c.xwi}
touch XWINGCD/{MUSIC/mainmenu.wav,TALK/ACKBAR/ackbar.p02}
plan install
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
truncate -s 89526528 install/1994/game.gog
plan
grep -q "complete 1, missing ''" plan
grep -q "/openxw/1994/game.gog" plan
