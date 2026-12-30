#!/bin/bash
# Teraburst's install rule, on made-up files
set -eu
cd "$(dirname "$0")/../config"
T=$(mktemp -d "${TMPDIR:-/tmp}/teraburstinst.XXXXXX")
trap 'rm -rf "$T"' EXIT
${CC:-cc} -O1 -w -o "$T/insttest" tests/insttest.c tr1psx.c -lpthread
mkdir -p "$T/install" "$T/tools"
plan() { "$T/insttest" "$T" "$1" "$1" "$T/tools" "${@:2}" > "$T/plan"; }
# another set of the board is not taken for it
touch "$T/install/sscope.zip"
plan teraburst
grep -q "plan: 0 files" "$T/plan"
touch "$T/install/TERABRST.ZIP"
plan teraburst install
grep -q "complete 1, missing ''" "$T/plan"
test -f "$T/teraburst/terabrst.zip"

# the OSD's lines, by the names and bits the program and the core know
head -c 20480 /dev/zero > "$T/mem"          # stands in for the core's memory
PND_OSD_MEM=$T/mem PND_OSD_FORCE=1 python3 -B ../launcher/pinedra_osd.py put ../teraburst/osd.txt > "$T/env"
grep -qx 'PND_OSD_MAP=monitor:25:1:2,weave:26:1:2,post:27:1:2,stick1:28:2:3,stick2:30:2:3,mouse:32:2:3,service:34:0:0' "$T/env"

# the line at the core's own bit, behind them and before the Video page: on the Hornet core with bit 5 at 0x8014 alone
eval "$(sed -n '/^osd_fixed() {$/,/^}$/p' ../hornet/start.sh)"
eval "$(sed -n '/^osd_rest() {$/,/^}$/p' ../launcher/pinedrad.sh)"
mkdir "$T/hornet"
cp ../launcher/pinedra_osd.py "$T/"
H=$T/hornet tag=0x544E4850 has=63
devmem() { case $1 in 0x31000010) echo $tag ;; 0x31008014) echo $has ;; *) echo 0x00010001 ;; esac; }
menu() { python3 -c 'import sys; print(open(sys.argv[1], "rb").read()[0x3000:0x4D00:8].split(b"\0")[0].decode())' "$T/mem"; }
export PND_OSD_MEM=$T/mem PND_OSD_FORCE=1 PND_OSD_MAP=x
OSD_REST=$T/rest
osd_rest > "$OSD_REST"
cd ../teraburst
put() { python3 -B ../launcher/pinedra_osd.py put osd.txt --rest "$OSD_REST" > /dev/null; }
put
before=$(menu)
osd_fixed
test "$(menu)" = "${before/;P1,Video;/;O[77],Sinden border,Off,On;P1,Video;}"
test "$(menu)" != "$before"
for no in "tag=0x52444E50" "has=31" "PND_OSD_MAP="; do
    tag=0x544E4850 has=63 PND_OSD_MAP=x
    eval "$no"
    put
    osd_fixed
    test "$(menu)" = "$before"
done
