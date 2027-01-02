#!/bin/bash
# Samurai Shodown 64 - Warriors Rage's install rule and OSD lines, on made-up files
set -eu
cd "$(dirname "$0")/../config"
T=$(mktemp -d "${TMPDIR:-/tmp}/sams64-2inst.XXXXXX")
trap 'rm -rf "$T"' EXIT
${CC:-cc} -O1 -w -o "$T/insttest" tests/insttest.c tr1psx.c -lpthread
mkdir -p "$T/install" "$T/tools"
plan() { "$T/insttest" "$T" "$1" "$1" "$T/tools" "${@:2}" > "$T/plan"; }
# the BIOS set alone is not the game
touch "$T/install/hng64.zip"
plan sams64-2
if grep -q "complete 1" "$T/plan"; then cat "$T/plan"; exit 1; fi
touch "$T/install/SAMS64_2.ZIP"
plan sams64-2 install
grep -q "complete 1, missing ''" "$T/plan"
test -f "$T/sams64-2/sams64_2.zip"
test -f "$T/sams64-2/hng64.zip"
# the board's other games take the BIOS set too
test -f "$T/install/hng64.zip"

# the OSD's lines, by the names and bits the program looks for
head -c 20480 /dev/zero > "$T/mem"          # stands in for the core's memory
PND_OSD_MEM=$T/mem PND_OSD_FORCE=1 python3 -B ../launcher/pinedra_osd.py put ../sams64-2/osd.txt > "$T/env"
grep -qx 'PND_OSD_MAP=service:25:0:0' "$T/env"
