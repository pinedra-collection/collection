#!/bin/bash
# engine_db.sh - where pinedra_engine.py finds Pinedra's database and writes update_all's filter: the section
# [pinedra_gpu] in whichever ini file MiSTer's Downloader takes it from (downloader.ini, the folder downloader/,
# downloader_*.ini, in that order), on a made-up card. And a game's install on a card whose kept offline package is
# older than the game: from the database when one of those files names it, a line that says what to do when none
# does. Status 0 when every case ends as expected.
set -u
L=$(cd "$(dirname "$0")/../../launcher" && pwd)
T=$(mktemp -d "${TMPDIR:-/tmp}/engine-db.XXXXXX")
trap 'rm -rf "$T"' EXIT
eng() { (cd "$L" && PND_FAT=$T/fat PYTHONDONTWRITEBYTECODE=1 python3 pinedra_engine.py "$@"); }
home() { (cd "$L" && PND_FAT=$T/fat PYTHONDONTWRITEBYTECODE=1 python3 -c 'import pinedra_engine as e; f, u = e.db_home(); print((f or "none").replace(e.FAT + "/", ""), u or "none")'); }
fail=0
want() {                                # want EXPECTED GOT TEXT
    if [ "$1" = "$2" ]; then echo "ok      $3"; else echo "FAILED  $3: expected '$1', got '$2'"; fail=1; fi
}
fresh() { rm -rf "$T/fat"; mkdir -p "$T/fat/pinedra"; }
URL=https://example.org/pinedra_gpu.json.zip

fresh
want "none none" "$(home)" "no ini file: no database"
want ok "$(eng filter quake)" "... and the filter is no error"

fresh
printf '[pinedra_gpu]\ndb_url = %s\n' "$URL" > "$T/fat/downloader_pinedra_gpu.ini"
want "downloader_pinedra_gpu.ini $URL" "$(home)" "the file Pinedra gives out"
eng filter quake q3 > /dev/null
want "[pinedra_gpu]|db_url = $URL|filter = pinedra q3 quake|" "$(tr '\n' '|' < "$T/fat/downloader_pinedra_gpu.ini")" "... gets the filter"
cp -p "$T/fat/downloader_pinedra_gpu.ini" "$T/keep"
sleep 1
eng filter q3 quake > /dev/null
want same "$([ "$T/fat/downloader_pinedra_gpu.ini" -nt "$T/keep" ] && echo written || echo same)" "the same filter again: the file is not written"
eng filter crazytaxi > /dev/null
want 1 "$(grep -c '^filter' "$T/fat/downloader_pinedra_gpu.ini")" "another filter takes the line's place"
want "filter = pinedra crazytaxi" "$(grep '^filter' "$T/fat/downloader_pinedra_gpu.ini")" "... with the new games"

# the section in the player's downloader.ini, between other sections, DOS line ends, a comment and a gap
fresh
printf '[MiSTer]\r\nbase_path = /media/fat/\r\n\r\n; Pinedra\r\n[Pinedra_GPU]\r\ndb_url = %s\r\n\r\n[other_db]\r\ndb_url = https://example.org/other.json\r\nfilter = arcade\r\n' "$URL" > "$T/fat/downloader.ini"
want "downloader.ini $URL" "$(home)" "the section in downloader.ini, its name in other letters"
eng filter quake > /dev/null
printf '[MiSTer]\r\nbase_path = /media/fat/\r\n\r\n; Pinedra\r\n[Pinedra_GPU]\r\ndb_url = %s\r\nfilter = pinedra quake\r\n\r\n[other_db]\r\ndb_url = https://example.org/other.json\r\nfilter = arcade\r\n' "$URL" > "$T/expected"
want same "$(cmp -s "$T/fat/downloader.ini" "$T/expected" && echo same || echo differs)" "... gets the filter in that section alone, every other byte as it was"
eng filter quake doom > /dev/null
want "1 1" "$(grep -c 'filter = pinedra doom quake' "$T/fat/downloader.ini") $(grep -c 'filter = arcade' "$T/fat/downloader.ini")" "... and the next one replaces Pinedra's line, not the other database's"

# the section twice: the Downloader uses the first file's, in its order
printf '[pinedra_gpu]\ndb_url = https://example.org/second.zip\n' > "$T/fat/downloader_pinedra_gpu.ini"
cp "$T/fat/downloader_pinedra_gpu.ini" "$T/keep"
eng filter q2 > /dev/null
want "downloader.ini $URL same" "$(home) $(cmp -s "$T/fat/downloader_pinedra_gpu.ini" "$T/keep" && echo same || echo written)" "in downloader.ini and in the drop-in: downloader.ini's, the drop-in left alone"

fresh
mkdir "$T/fat/downloader"
printf '[pinedra_gpu]\ndb_url = %s' "$URL" > "$T/fat/downloader/pinedra.ini"      # (no line end after its last line)
printf '[pinedra_gpu]\ndb_url = https://example.org/second.zip\n' > "$T/fat/downloader_aaa.ini"
printf '[pinedra_gpu]\ndb_url = https://example.org/hidden.zip\n' > "$T/fat/downloader/.hidden.ini"
want "downloader/pinedra.ini $URL" "$(home)" "in the folder downloader/ and in a drop-in: the folder's, a hidden file not read"
eng filter quake > /dev/null
want "[pinedra_gpu]|db_url = $URL|filter = pinedra quake|" "$(tr '\n' '|' < "$T/fat/downloader/pinedra.ini")" "... gets the filter on a line of its own"

fresh
printf '[other_db]\ndb_url = https://example.org/other.json\n' > "$T/fat/downloader_aaa.ini"
printf '[pinedra_gpu]\ndb_url = %s\n\n[later_db]\ndb_url = https://example.org/later.json\n' "$URL" > "$T/fat/downloader_my_databases.ini"
want "downloader_my_databases.ini $URL" "$(home)" "a drop-in under another name, among other databases"
eng filter quake > /dev/null
want "[pinedra_gpu]|db_url = $URL|filter = pinedra quake||[later_db]|db_url = https://example.org/later.json|" "$(tr '\n' '|' < "$T/fat/downloader_my_databases.ini")" "... gets the filter before the gap to the next section"

fresh
printf '[pinedra_gpu]\n; db_url = https://example.org/off.zip\n' > "$T/fat/downloader.ini"
want "downloader.ini none" "$(home)" "a section that names no address"

# a card installed from an offline package before the game came, updated by update_all since
card() {                                # card: the kept package of release OLD without the game, the release NEW installed
    fresh
    mkdir -p "$T/pk/pinedra/quake" "$T/db/pinedra/newgame"
    printf 'release OLD\n' > "$T/pk/pinedra/VERSIONS"
    echo engine > "$T/pk/pinedra/quake/run.sh"
    (cd "$T/pk" && find pinedra -type f ! -name MANIFEST | sort | while read -r f; do echo "$(sha256sum < "$f" | cut -d' ' -f1)  $f"; done > pinedra/MANIFEST)
    tar -C "$T/pk" -czf "$T/fat/pinedra/package.tar.gz" pinedra
    printf 'release NEW\n' > "$T/fat/pinedra/VERSIONS"
    echo "the new game's" > "$T/db/pinedra/newgame/run.sh"
    python3 - "$T" << 'PY'
import hashlib, json, sys, zipfile
t = sys.argv[1]
f = t + "/db/pinedra/newgame/run.sh"
data = open(f, "rb").read()
db = {"db_id": "pinedra_gpu", "files": {"pinedra/newgame/run.sh": {"hash": hashlib.md5(data).hexdigest(), "size": len(data),
      "url": "file://" + f, "tags": ["newgame"]}}}
with zipfile.ZipFile(t + "/db.json.zip", "w") as z:
    z.writestr("pinedra_gpu.json", json.dumps(db))
PY
}
card
printf '[MiSTer]\n\n[pinedra_gpu]\ndb_url = file://%s/db.json.zip\n' "$T" > "$T/fat/downloader.ini"
out=$(eng install newgame 2>&1 | tail -n 1)
want "ok the new game's" "$out $(cat "$T/fat/pinedra/newgame/run.sh" 2> /dev/null)" "the database's section in downloader.ini: the game's files come from the database"
card
out=$(eng install newgame 2>&1 | tail -n 1)
want "error this card's offline package (OLD) is from before this game, and no downloader ini names Pinedra's database. Put downloader_pinedra_gpu.ini into the card's top folder, then try again" "$out" "no ini file names the database: the line says what to do"
want yes "$([ ${#out} -le 196 ] && echo yes || echo "${#out}")" "... within the 190 characters Pinedra Collection shows"
card
out=$(eng install quake 2>&1 | tail -n 1)
want "ok engine" "$out $(cat "$T/fat/pinedra/quake/run.sh" 2> /dev/null)" "... and a game the old package holds still installs from it"

exit $fail
