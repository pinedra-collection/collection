#!/bin/bash
set -eu
cd "$(dirname "$0")/../config"
T=$(mktemp -d "${TMPDIR:-/tmp}/opentie.XXXXXX")
trap 'rm -rf "$T"' EXIT
${CC:-cc} -O1 -w -o "$T/insttest" tests/insttest.c tr1psx.c -lpthread
mkdir -p "$T"/{tools,opentie/user,install/1994}
cd "$T"
plan() { "$T/insttest" "$T" opentie opentie "$T/tools" "$@" > plan; }
touch install/1994/STRINGS.DAT
plan
grep -q 'complete 0' plan
for year in 1995 1998; do
    d=install/$year
    mkdir -p "$d"/{mission,resource,cp320,cp640,res320,res640,voice/1M1,astream}
    touch "$d"/{tiny.fnt,vga.pac,mission/example.tie,resource/title.lfd,cp{320,640}/tie.pnl,res{320,640}/map.lfd}
    touch "$d"/{voice/1M1/test.voc,astream/example.wrk,MY.TFR,track01.wav,setup.exe}
    echo "$year" > "$d/strings.dat"
    echo "$year" > "$d/resource/mainmenu.lfd"
done
touch install/1995/resource/{adlib.lfd,tiemusic.lfd,tiemus2.lfd,battle.gmd}
mkdir install/1998/ivfiles
touch install/1998/resource/{mm,brief,reg,train}640.lfd
mv install/1995 cd
plan
grep -q "complete 0, missing '1998/IVFILES/XWING.OPT'" plan
touch install/1998/ivfiles/xwing.opt
plan
grep -q "complete 1, missing ''" plan
mv install/1998 win
mv cd install/1995
plan
grep -q "complete 1, missing ''" plan
mv win install/1998
mv install/1998/ivfiles/xwing.opt model
plan
grep -q "complete 0, missing '1998/IVFILES/XWING.OPT'" plan
mv model install/1998/ivfiles/xwing.opt
echo player > opentie/user/MY.TFR
plan install
grep -q "complete 1, missing ''" plan
for year in 1995 1998; do
    grep -q "$year" "opentie/$year/RESOURCE/MAINMENU.LFD"
    test -f "opentie/$year/VOICE/1M1/test.voc"
    test -f "opentie/$year/ASTREAM/EXAMPLE.WRK"
    test -f "install/$year/MY.TFR"
    test -f "install/$year/track01.wav"
    test -f "install/$year/setup.exe"
done
test -f opentie/1998/IVFILES/XWING.OPT
test -f opentie/1995/RESOURCE/BATTLE.GMD
grep -q player opentie/user/MY.TFR
test ! -e opentie/1994
