#!/bin/bash
# Lumines' and Lumines II's install rules, on made-up images: taken by the disc's number whatever the file's name, .iso and
# .cso (deflated and stored sectors), each game its own; and main.sh: MiSTer.ini's section only after the player's yes.
set -eu
cd "$(dirname "$0")/.."
T=$(mktemp -d "${TMPDIR:-/tmp}/lumines.XXXXXX")
trap 'rm -rf "$T"' EXIT
${CC:-cc} -O1 -w -o "$T/insttest" tests/insttest.c tr1psx.c -lpthread
mkdir -p "$T/install" "$T/tools"
plan() { "$T/insttest" "$T" "$1" "$1" "$T/tools" "${@:2}" > "$T/plan"; }
# image FILE ID [cso|stored]
image() {
    python3 - "$@" << 'PY'
import struct, sys, zlib
d = bytearray(20 * 2048)
d[0x8000:0x8006] = b"\1CD001"
d[0x8373:0x8373 + len(sys.argv[2])] = sys.argv[2].encode()
if len(sys.argv) > 3:
    n, at, table, body = len(d) // 2048, 24 + 4 * 21, [], b""
    for i in range(n):
        c = zlib.compressobj(9, zlib.DEFLATED, -15)
        s = bytes(d[i * 2048:i * 2048 + 2048])
        s = s if sys.argv[3] == "stored" else c.compress(s) + c.flush()
        table.append(at + len(body) | (sys.argv[3] == "stored") << 31)
        body += s
    d = b"CISO" + struct.pack("<IQIBBH", 0, len(d), 2048, 1, 0, 0) + struct.pack("<21I", *table, at + len(body)) + body
open(sys.argv[1], "wb").write(d)
PY
}
image "$T/install/Player's \"own\" copy.iso" "ULUS-10002|F0C0"
image "$T/install/second.CSO" "ULUS-10183|9F7E" cso
image "$T/install/europe.iso" "ULES-00043|1111"
head -c 5000 /dev/urandom > "$T/install/short.cso"
plan lumines install
grep -q "plan: 1 files, .*complete 1" "$T/plan"
test -f "$T/lumines/lumines.iso"
plan lumines2 install
grep -q "plan: 1 files, .*complete 1" "$T/plan"
test -f "$T/lumines2/lumines2.cso"
test -f "$T/install/europe.iso" && test -f "$T/install/short.cso"      # another release and no image: left there
rm -rf "$T/lumines2"
plan lumines2
grep -q "plan: 0 files, .*complete 0" "$T/plan"
image "$T/install/second.cso" "ULUS-10183|9F7E" stored
plan lumines2 install
test -f "$T/lumines2/lumines2.cso"

G=$T/pinedra/lumines
mkdir -p "$G/port"
cp ../lumines/*.sh "$G/"
echo program > "$G/port/MiSTer_LUMINES"
printf '[MiSTer]\r\nvideo_mode=8' > "$T/MiSTer.ini"
run() { PND_FAT=$T PND_INI_YES=$1 PYTHONDONTWRITEBYTECODE=1 python3 ../launcher/pinedra_engine.py prepare lumines; }
[ "$(run 0)" = ok ] && [ "$(wc -l < "$T/MiSTer.ini")" = 1 ] && [ ! -e "$T/MiSTer_LUMINES" ]     # not asked: nothing of it
run 1 > /dev/null
run 0 > /dev/null
[ "$(grep -cxF '[p_Lumines]' "$T/MiSTer.ini")" = 1 ] && [ "$(grep -cx 'main=MiSTer_LUMINES' "$T/MiSTer.ini")" = 1 ] && [ -x "$T/MiSTer_LUMINES" ]
printf '[Lumines]\nmain=MiSTer_LUMINES\n' >> "$T/MiSTer.ini"            # the port installed by itself has the same program
PND_FAT=$T sh "$G/main.sh" --remove
[ -e "$T/MiSTer_LUMINES" ] && ! grep -q 'p_Lumines' "$T/MiSTer.ini"
echo "lumines_install: ok"
