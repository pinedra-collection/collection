#!/bin/bash
# Thrill Drive's install rule, on made-up files
set -eu
cd "$(dirname "$0")/../config"
T=$(mktemp -d "${TMPDIR:-/tmp}/thrilldriveinst.XXXXXX")
trap 'rm -rf "$T"' EXIT
${CC:-cc} -O1 -w -o "$T/insttest" tests/insttest.c tr1psx.c -lpthread
mkdir -p "$T/install" "$T/tools"
plan() { "$T/insttest" "$T" "$1" "$1" "$T/tools" "${@:2}" > "$T/plan"; }
# another set of the board is not taken for it
touch "$T/install/sscope.zip"
plan thrilldrive
grep -q "plan: 0 files" "$T/plan"
touch "$T/install/THRILLD.ZIP"
plan thrilldrive install
grep -q "complete 1, missing ''" "$T/plan"
test -f "$T/thrilldrive/thrilld.zip"
touch "$T/install/thrilldgeu.zip"
plan thrilldrive install
grep -q "complete 1, missing ''" "$T/plan"
test -f "$T/thrilldrive/thrilldgeu.zip"

# the OSD's lines, by the names and bits the program and the core know
head -c 20480 /dev/zero > "$T/mem"          # stands in for the core's memory
PND_OSD_MEM=$T/mem PND_OSD_FORCE=1 python3 -B ../launcher/pinedra_osd.py put ../thrilldrive/osd.txt > "$T/env"
grep -qx 'PND_OSD_MAP=monitor:25:1:2,weave:26:1:2,flipv:27:1:2,fliph:28:1:2,post:29:1:2,service:30:0:0' "$T/env"
