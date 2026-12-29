#!/bin/bash
# Gradius IV's install rule, on made-up files
set -eu
cd "$(dirname "$0")/../config"
T=$(mktemp -d "${TMPDIR:-/tmp}/gradius4inst.XXXXXX")
trap 'rm -rf "$T"' EXIT
${CC:-cc} -O1 -w -o "$T/insttest" tests/insttest.c tr1psx.c -lpthread
mkdir -p "$T/install" "$T/tools"
plan() { "$T/insttest" "$T" "$1" "$1" "$T/tools" "${@:2}" > "$T/plan"; }
# another set of the board is not taken for it
touch "$T/install/sscope.zip"
plan gradius4
grep -q "plan: 0 files" "$T/plan"
touch "$T/install/GRADIUS4.ZIP"
plan gradius4 install
grep -q "complete 1, missing ''" "$T/plan"
test -f "$T/gradius4/gradius4.zip"

# the OSD's lines, by the names and bits the program and the core know
head -c 20480 /dev/zero > "$T/mem"          # stands in for the core's memory
PND_OSD_MEM=$T/mem PND_OSD_FORCE=1 python3 -B ../launcher/pinedra_osd.py put ../gradius4/osd.txt > "$T/env"
grep -qx 'PND_OSD_MAP=monitor:25:1:2,flipv:26:1:2,fliph:27:1:2,post:28:1:2,service:29:0:0' "$T/env"
