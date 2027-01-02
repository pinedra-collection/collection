#!/bin/bash
# tools/titles.py on a made-up tree: the order (by id), the C tables' rows,
# cores.txt, shared.txt and CORE_FILES' rows out of the cores, the documents' blocks, and the mistakes it refuses. Then
# the repository's own files: every document can be made, GUIDE.md lists the schema's keys, and each file is as
# port.schema.json has it (with Python's jsonschema, which the CI has).
set -eu
cd "$(dirname "$0")/../../.."
T=$(mktemp -d "${TMPDIR:-/tmp}/titlestest.XXXXXX")
trap 'rm -rf "$T"' EXIT
no() { echo "titles: $*"; exit 1; }
mkdir -p "$T/tools" "$T/ports/launcher" "$T/release"
cp tools/titles.py "$T/tools/"
D=$T/ports
# title ID "the file's first lines" "port's lines", then its games' from stdin
title() { mkdir -p "$D/$1"; { printf 'id = "%s"\n%s\n[port]\nengine = "P"\nauthors = []\nrepo = []\ninstalled-file = "x"\n%s\n' "$1" "$2" "$3"; cat; } > "$D/$1/port.toml"; }
# game ID "Title" "its lines" "the lines behind"
credits='platform = []
categories = ["Arcade", "Demos"]
developers = []
publishers = []
year = ""
blurb = ""'
game() { printf '[[game]]\nid = "%s"\ntitle = "%s"\n'"$credits"'\n%s\n[game.data]\nmissing-msg = "m"\neditions = [{ edition = "Full", file = "f" }]\n[game.catalogue]\ndescription = "b"\nprerequisites = "d"\n%s\n' "$@"; [ -n "${bare:-}" ] || echo "$art"; }
art='[[game.artwork.picture]]
[[game.artwork.picture.layer]]
entry = "a.png"'
get='[[game.download]]
kind = "game"
[[game.download.step]]
do = "fetch"
url = "https://www.example.org/a.zip"
size = 5
sha256 = "00"
[[game.download.step]]
do = "place-files"
files = [{ name = "a", size = 7 }]'
beta() { title beta "" "" < <(game beta Beta "${1:-}" "${2:-$get}"); }
{ game zebra Zebra 'cores = [{ gpu = "es2" }]' "$get"; game two "Zebra Two" 'cores = [{ gpu = "es2" }]' '[documents]
guide-entry = """
- Zebra
"""
guide = """
Zebra
text.
"""'; } | title zebra 'programs = ["zeb", "zeb2"]
shares = ["timidity"]' ''
beta
game alpha Alpha 'cores = [{ gpu = "vr2" }, { name = "p_Alpha Old" }]' "$get
[documents]
guide-entry = \"\"\"
- Alpha
\"\"\"
guide = \"\"\"
Alpha text.
\"\"\"" | title alpha '' 'own-main = true'
sed -i 's/^authors = .*/authors = ["S\\u00e9rgio", "B Studio"]/' "$D/alpha/port.toml"
printf '# head\n@titles@\n# tail\n' > "$T/ports/launcher/cores.in.txt"
echo '# head' > "$T/ports/launcher/shared.in.txt"
printf 'Top\n<!-- titles: guide_list -->\nold\n<!-- /titles -->\n<!-- titles: names get_game -->\n<!-- /titles -->\n<!-- titles: guide -->\n<!-- /titles -->\nEnd\n' > "$T/release/README.md"
printf '<!-- titles: catalogue -->\n| Title |\n|---|\n| old |\n<!-- /titles -->\n' > "$T/ports/README.md"
echo none > "$T/NOTICE.md"
make() { python3 "$T/tools/titles.py" "$@" 2> "$T/err"; }

make || no "$(cat "$T/err")"
[ "$(sed -n 's/^    { "\([a-z]*\)", .*/\1/p' "$T/ports/config/gen/games.inc" | tr '\n' ' ')" = "alpha beta zebra two " ] || no "the order"
grep -q '"alpha", "Alpha"' "$T/ports/config/gen/games.inc" || no "a game's title"
[ "$(sed -n 's/^    { \(.*\) },$/\1/p' "$T/ports/config/gen/porters.inc" | tr '\n' ' ')" = '"alpha", "Sergio" "alpha", "B Studio" ' ] || no "who ported it"
[ "$(cat "$T/ports/launcher/cores.txt")" = "# head
p_Alpha|alpha|main|pinedra/vr2core/Pinedra SPEC VR2
p_Alpha Old|alpha|main
p_Beta|beta|run
p_Zebra|zebra|run|pinedra/es2core/Pinedra ES2
p_Zebra Two|zebra|two|pinedra/es2core/Pinedra ES2
#program zeb
#program zeb2
# tail" ] || no "cores.txt: $(cat "$T/ports/launcher/cores.txt")"
[ "$(cat "$T/ports/launcher/shared.txt")" = "# head
es2core zebra
timidity zebra
vr2core alpha" ] || no "shared.txt: $(cat "$T/ports/launcher/shared.txt")"
[ "$(grep '{' "$T/ports/config/gen/core_files.inc")" = '    { "alpha", "vr2core/Pinedra SPEC VR2" },
    { "zebra", "es2core/Pinedra ES2" },
    { "two", "es2core/Pinedra ES2" },' ] || no "CORE_FILES' rows"
[ -f "$T/ports/config/gen/descs.inc" ] || no "no file for a table without rows"
touch -t 200001010000 "$T/ports/config/gen/games.inc"
make && [ -z "$(find "$T/ports/config/gen/games.inc" -newer "$T/NOTICE.md")" ] || no "a file that is as it was written again"

if make check-docs; then no "check-docs passes documents that are not made"; fi
make docs && make check-docs || no "$(cat "$T/err")"
[ "$(cat "$T/release/README.md")" = "Top
<!-- titles: guide_list -->
- Alpha
- Zebra
<!-- /titles -->
<!-- titles: names get_game -->
Alpha, Beta and Zebra.
<!-- /titles -->
<!-- titles: guide -->
Alpha text.

Zebra
text.
<!-- /titles -->
End" ] || no "the guide: $(cat "$T/release/README.md")"
[ "$(cat "$T/ports/README.md")" = "<!-- titles: catalogue -->
| Title |
|---|
| Alpha (\`alpha\`) | \`alpha\` | b | d |
| Beta (\`beta\`) | \`beta\` | b | d |
| Zebra (\`zebra\`) | \`zebra\` | b | d |
| Zebra Two (\`two\`) | \`zebra\` | b | d |
<!-- /titles -->" ] || no "the catalogue: $(cat "$T/ports/README.md")"

# the flags: the settings' own, and the step "prepare"
touch "$D/beta/prepare.sh"
beta '' "$get
[game.install]
source = \"copy-only\"
prerequisites = \"p\"
prerequisites-short = \"p\"
[[game.install.file]]
match = \"f\"
[[game.install.step]]
do = \"place-files\"
[[game.install.step]]
do = \"prepare\"
[game.settings]
analog-video-only = true"
make || no "$(cat "$T/err")"
grep -qx '    { "beta", GF_PREPARE | GF_ANALOG_ONLY },' "$T/ports/config/gen/flags.inc" || no "the flags: $(cat "$T/ports/config/gen/flags.inc")"
rm "$D/beta/prepare.sh"
beta

# what may be left out: the port's engine, made from its one author, and the id of the package's own game
sed -i '/^engine = "P"$/d; s/^authors = \[\]$/authors = ["Ann"]/; /^\[\[game\]\]$/{n;d}' "$D/beta/port.toml"
make || no "$(cat "$T/err")"
grep -A1 '^    { "beta", "Beta", "beta", "run", "x", "Ann.s port",$' "$T/ports/config/gen/games.inc" > /dev/null || no "a port without an engine, a game without an id"

grep -qxF '    { "beta", 1u << CAT_ARCADE | 1u << CAT_DEMO },' "$T/ports/config/gen/categories.inc" || no "the categories"
# the names are the same, in the same order, in config.c's menu and enum, titles.py and the schema
python3 -B - << 'END' || no "the categories' names differ"
import json, re, sys
sys.path.insert(0, 'tools')
from titles import CATEGORIES
text = open('ports/config/config.c', encoding='utf-8').read()
row = text[text.index('{ "Category", "category"') + 1:]
menu = re.findall(r'"([^"]*)"', row[row.index('{'):row.index('}')])
enum = re.split(r',\s*', re.search(r'enum \{ (CAT_ALL,.*?), NCAT \}', text, re.S)[1])
schema = json.load(open('ports/config/ports/port.schema.json', encoding='utf-8'))
names = schema['definitions']['game']['properties']['categories']['items']['enum']
sys.exit(not (menu[2:] == names == list(CATEGORIES) and enum[2:] == list(CATEGORIES.values())))
END

# what it refuses, each named
refused() { if make; then no "taken: $1"; fi; grep -qF -- "$1" "$T/err" || no "$1: $(cat "$T/err")"; }
echo > "$D/beta/game.inc"; refused 'beta/game.inc'; rm "$D/beta/game.inc"
sed -i 's/^categories = .*/categories = ["Racing"]/' "$D/beta/port.toml"; refused 'categories has "Racing"'
sed -i '/^categories = /d' "$D/beta/port.toml"; refused 'categories'; beta
echo 'mkdir "$W/beto-mister"' > "$D/beta/build.sh"; refused 'makes no beta-mister'; rm "$D/beta/build.sh"
mkdir "$D/gamma"; cp "$D/beta/port.toml" "$D/gamma/"; refused 'the id "beta" is in'; rm -r "$D/gamma"
beta
sed -i 's/, file = "f"//' "$D/beta/port.toml"
refused 'an edition without file'
# built_in "the port's lines" "the lines behind": beta with its data in its program
built_in() { title beta '' "${1:-}" < <(game beta Beta '' "${2:-}"); sed -i 's/, file = "f"//; s/^missing-msg = .*/built-in = true/' "$D/beta/port.toml"; }
built_in; make || no "$(cat "$T/err")"
grep -Fq '{ NULL }, { "Full" }' "$D/config/gen/games.inc" || no "built-in edition"
built_in 'own-main = true'; refused 'one edition without a file'
built_in 'delivery = "download"'; refused 'one edition without a file'
built_in; sed -i 's/^editions = .*/editions = [{ edition = "A" }, { edition = "B" }]/' "$D/beta/port.toml"; refused 'one edition without a file'
built_in; sed -i 's/{ edition = "Full" }/{ edition = "Full", file = "f" }/' "$D/beta/port.toml"; refused 'one edition without a file'
built_in; sed -i 's/^built-in = true/&\nmissing-msg = "m"/' "$D/beta/port.toml"; refused 'missing-msg is no key here'
built_in '' "$get"; refused 'goes without [game.install]'
built_in '' '[game.install]
source = "pc"'; refused 'goes without [game.install]'
beta; sed -i '/^missing-msg/d' "$D/beta/port.toml"; refused 'no missing-msg'
beta 'blurp = "x"'; refused 'game "beta": blurp is no key here'
credits=${credits/'year = ""'/'year = "1999"'}; beta; refused 'year is not a whole number'
credits=${credits/'year = "1999"'/}; beta; refused 'no year: where it is not known, ""'
credits=${credits/'publishers = []'/'year = 1999'}; beta; refused 'no publishers: where it is not known, []'
credits=$credits$'\npublishers = ["Somebody"]'; beta; make || no "$(cat "$T/err")"
beta '' $'[game.settings]\nrow = ""'; refused 'row is empty'
sed -i '/^engine = "P"$/d' "$D/beta/port.toml"; refused 'no engine: only one author can stand for it'
sourced() { beta "[[game.source]]
$1"; }
sourced 'reference = ["publisher"]
url = "https://www.example.org/"'; make || no "$(cat "$T/err")"
sourced 'reference = ["publisher"]
note = "n"'; make || no "$(cat "$T/err")"
sourced 'reference = ["publisher"]'; refused 'no url, and no note'
sourced 'reference = ["developer"]
note = "n"'; refused 'reference names "developer", which is empty'
sourced 'reference = ["title"]
note = "n"'; refused 'reference names "title", which is none of'
beta 'cores = [{ gpu = "es3" }]'; refused 'gpu = "es3" is none of'
# a core's name as long as MiSTer keeps (31), one more, and a title that is too long without a name for its core
beta 'cores = [{ name = "p_456789012345678901234567890123" }]'; refused 'has 32 characters, MiSTer keeps 31'
beta 'cores = [{ name = "p_45678901234567890123456789012" }]'; make || no "$(cat "$T/err")"
long() { title beta '' '' < <(game beta 'Thirty Characters in the Title' "$1" "$get"); }
long ''; refused 'the core'\''s name "p_Thirty Characters in the Title" has 32 characters'
long 'cores = [{ name = "p_Thirty" }]'; make || no "$(cat "$T/err")"
beta 'expands = "gamma"'; refused 'expands = "gamma"'
beta 'expands = "x'; refused 'beta/port.toml: '
beta '' "${get/kind = \"game\"/}"; refused 'no kind'
beta '' "$get
[[game.download.step]]
do = \"skip\"
bytes = 1"; refused '"skip" is out of order'
beta '' '[game.settings]
row = "beta-row"'; refused '"beta-row" is no setting'
beta '' '[game.settings]
fixed-sizes = true'; refused 'fixed-sizes without sizes'
beta '' '[game.settings.window-size]
files = ["f"]
format = "yaml"
height = "h"'; refused 'a height alone needs modes'
install='[game.install]
source = "pc"
prerequisites = "p"
prerequisites-short = "p"
[[game.install.step]]
do = "place-files"
[[game.install.file]]
match = ["a", "b"]'
beta '' "$install"; make || no "$(cat "$T/err")"
beta '' "$install
edition = \"x\""; refused 'edition and complete go with side-by-side'
beta '' "$install
target = \"c\""; refused 'target is for one file'
beta '' "$install"
sed -i 's/^editions = .*/side-by-side = true\neditions = [{ id = "x", edition = "X" }]/' "$D/beta/port.toml"; refused 'the edition "x" has no file'
sed -i 's/^match = .*/match = "a"\nrequired = true/' "$D/beta/port.toml"; refused 'the edition "x" has no file'
sed -i 's/^required = true/&\nedition = "x"/' "$D/beta/port.toml"; make || no "$(cat "$T/err")"
sed -i 's/^required = true/&\ncomplete = true/' "$D/beta/port.toml"; refused 'required and complete exclude each other'
pcm() { beta '' "[game.music]
sources = [{ $1 }]"; }
pcm 'format = "pcm", at = "m", rate = 44100'; make || no "$(cat "$T/err")"
grep -qF '{ "beta", "pcm:44100 m" }' "$T/ports/config/gen/music_sources.inc" || no "the rate of a pcm source"
pcm 'format = "pcm", at = "m"'; refused 'no rate'
pcm 'format = "pcm", at = "m", rate = 96000'; refused 'rate = 96000 is not from'
pcm 'format = "folder", at = "m", rate = 48000'; refused 'rate is no key here'
bare=1
beta; refused 'no picture for its tile'
beta '' "$get
[game.artwork]"; refused 'artwork is empty'
beta '' "$get
[game.artwork.thumbnail]
url = \"https://www.example.org/a.png\""; make || no "$(cat "$T/err")"
bare=
beta 'size-mb = "x"'; refused 'size-mb is not a whole number'
title beta '' '' < <(game two Beta '' ''); refused 'the game id "two" is in'
title beta '' '' < /dev/null; refused 'no [[game]]'
rm "$D/beta/port.toml"; make || no "a folder without a port.toml: $(cat "$T/err")"
rm "$D"/*/port.toml; refused 'no titles in'

# the repository's own
mkdir "$T/own"
tar cf - tools/titles.py ports/config/ports ports/*/port.toml ports/*/*.inc ports/*/build.sh ports/*/prepare.sh ports/launcher/*.in.txt ports/README.md NOTICE.md release/README.md | tar xf - -C "$T/own"
python3 "$T/own/tools/titles.py" docs && python3 "$T/own/tools/titles.py" check-docs || no "the documents"
python3 tools/titles.py check-keys || no "GUIDE.md"
if python3 -c 'import jsonschema' 2> /dev/null; then
    python3 - ports <<'END' || no "not as port.schema.json has it"
import json, pathlib, sys, tomllib, jsonschema
ports, wrong = pathlib.Path(sys.argv[1]), 0
schema = jsonschema.Draft7Validator(json.loads((ports / 'config/ports/port.schema.json').read_text(encoding='utf-8')))
for f in sorted(ports.glob('*/port.toml')):
    for e in schema.iter_errors(tomllib.loads(f.read_text(encoding='utf-8'))):
        wrong = 1
        print('%s: %s: %s' % (f, '.'.join(map(str, e.path)), e.message))
sys.exit(wrong)
END
else
    echo "titles: not checked against port.schema.json: no jsonschema (python3-jsonschema)"
fi
echo "titles: ok"
