#!/bin/bash
set -eu
cd "$(dirname "$0")/../config"
T=$(mktemp -d "${TMPDIR:-/tmp}/rogueinst.XXXXXX")
trap 'rm -rf "$T"' EXIT
${CC:-cc} -O1 -w -o "$T/insttest" tests/insttest.c tr1psx.c -lpthread
${CC:-cc} -O1 -o "$T/test_config" ../rogue3d/test_config.c
mkdir -p "$T"/{rogue3d,tools,install/Rogue/Data/out}
cd "$T/install/Rogue/Data/out"
plan() { "$T/insttest" "$T" rogue3d rogue3d "$T/tools" "$@" > "$T/plan"; }
touch other.exe
truncate -s 96 data.Hdr
truncate -s 100 Data.dat
plan install
grep -q "complete 0, missing 'DATA.DAT'" "$T/plan"
test -f Data.dat && test -f data.Hdr
truncate -s 31670192 Data.dat
plan install
grep -q "complete 1, missing ''" "$T/plan"
test -f "$T/rogue3d/DATA.HDR"
test -f "$T/rogue3d/DATA.DAT"
test -f other.exe
cd "$T/rogue3d"
printf 'distance=1\nfog=2\nfilter=0\nprofile=0\nresolution=1\nmipmaps=1\nmsaa=1\naspect=0\n' > mister-video.cfg
"$T/test_config"
printf 'distance=1\nfog=2\nfilter=0\nprofile=0\nresolution=2\nmipmaps=1\nmsaa=1\naspect=1\n' | cmp - mister-video.cfg

mkdir -p "$T/gog"/{install,rogue3d}
touch "$T/gog/install/setup_sw_rogue_squadron3d_2.0.0.3.exe"
cat > "$T/tools/innoextract" <<'LIST'
#!/bin/sh
echo '96 app/ROGUE/DATA/OUT/DATA.HDR'
echo '31670192 app/ROGUE/DATA/OUT/DATA.DAT'
echo '500 app/ROGUE/Rogue Squadron.EXE'
LIST
chmod +x "$T/tools/innoextract"
"$T/insttest" "$T/gog" rogue3d rogue3d "$T/tools" > "$T/plan"
grep -q "plan: 2 files, 31670288 bytes, .*complete 1, missing '', setups 1" "$T/plan"
