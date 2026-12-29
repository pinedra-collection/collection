#!/bin/bash
# Exercise the real install planner with harmless stand-ins for Tomb Raider media.
set -eu
cd "$(dirname "$0")/../config"
T=$(mktemp -d "${TMPDIR:-/tmp}/openlara-install.XXXXXX")
trap 'rm -rf "$T"' EXIT
${CC:-cc} -O1 -o "$T/insttest" tests/insttest.c tr1psx.c -lpthread
mkdir -p "$T/tools" "$T/install/openlara-ps1/"{FMV,DELDATA,audio/1,PSXDATA}
mkdir -p "$T/install/other-game/FMV" "$T/openlara/home"
touch "$T/install/openlara-ps1/"{FMV/snow.fmv,DELDATA/aztecloa.raw,audio/1/track_11.wav,audio/1/track_57.wav,PSXDATA/GYM.PSX}
touch "$T/install/other-game/FMV/SNOW.FMV"
plan() { "$T/insttest" "$T" openlara openlara "$T/tools"; }
plan > "$T/ps1-only.log"
grep -Fq "complete 0, missing 'level1.phd'" "$T/ps1-only.log"
mkdir -p "$T/install/pc/"{DATA,FMV,audio/1}
touch "$T/install/pc/"{DATA/level1.phd,FMV/snow.rpl,audio/1/004.mp3,audio/1/005.mp3}
touch "$T/openlara/home/save-placeholder"
plan > "$T/hybrid.log"
grep -Fq "plan: 7 files," "$T/hybrid.log"
grep -Fq "complete 1" "$T/hybrid.log"
grep -Fq "/openlara-ps1/FMV/snow.fmv -> /openlara/FMV/SNOW.FMV" "$T/hybrid.log"
grep -Fq "/openlara-ps1/DELDATA/aztecloa.raw -> /openlara/DELDATA/AZTECLOA.RAW" "$T/hybrid.log"
grep -Fq "/openlara-ps1/audio/1/track_11.wav -> /openlara/audio/1/track_11.wav" "$T/hybrid.log"
grep -Fq "/pc/FMV/snow.rpl -> /openlara/FMV/SNOW.RPL" "$T/hybrid.log"
if grep -Eq "other-game|track_57.wav|GYM.PSX|save-placeholder" "$T/hybrid.log"; then exit 1; fi
"$T/insttest" "$T" openlara openlara "$T/tools" install
test -f "$T/openlara/home/save-placeholder"
plan > "$T/installed.log"
grep -Fq "plan: 0 files," "$T/installed.log"

# Bring over additional PlayStation media after the PC game is already installed.
printf saved > "$T/openlara/home/save-placeholder"
mkdir -p "$T/install/openlara-ps1/FMV"
printf movie > "$T/install/openlara-ps1/FMV/cafe.fmv"
plan > "$T/add-media.log"
grep -Fq "plan: 1 files," "$T/add-media.log"
grep -Fq "complete 1" "$T/add-media.log"
"$T/insttest" "$T" openlara openlara "$T/tools" install
test "$(cat "$T/openlara/FMV/CAFE.FMV")" = movie
test "$(cat "$T/openlara/home/save-placeholder")" = saved

# A filename cannot make another PlayStation game a Tomb Raider disc.
${CC:-cc} -O1 -o "$T/disc-fixture" tests/tr1_disc_fixture.c
"$T/disc-fixture" "$T/install" "Tomb Raider (USA)" "SLUS_999.99"
"$T/disc-fixture" "$T/install" "My PS1 Backup" "SLUS_001.52"
plan > "$T/disc-scan.log"
grep -Fq "PlayStation disc: $T/install/My PS1 Backup.cue" "$T/disc-scan.log"
if grep -Eq "PlayStation disc: .*Tomb Raider|multiple matches" "$T/disc-scan.log"; then exit 1; fi
test -f "$T/install/Tomb Raider (USA).bin"
