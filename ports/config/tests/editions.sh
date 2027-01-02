#!/bin/bash
# Editions side by side, and the window's size in YAML and by groups: a made-up title in a copy of the tree, through
# tools/titles.py, install.c and gamecfg.c.
set -eu
cd "$(dirname "$0")/../../.."
T=$(mktemp -d "${TMPDIR:-/tmp}/editions.XXXXXX")
trap 'rm -rf "$T"' EXIT
no() { echo "editions: $*"; cat "$T/plan" 2> /dev/null; exit 1; }
mkdir "$T/tree"
tar cf - tools/titles.py ports/config/*.[ch] ports/config/tests/insttest.c ports/*/port.toml ports/*/*.inc ports/*/prepare.sh \
    ports/launcher/*.in.txt | tar xf - -C "$T/tree"
mkdir "$T/tree/ports/sample"
game() { cat <<END
[[game]]
$1
title = "Sample"
platform = []
categories = ["Arcade"]
developers = []
publishers = []
year = ""
blurb = ""
[game.catalogue]
description = "d"
prerequisites = "p"
[game.settings]
sizes = ["640x480"]
fixed-sizes = true
[[game.artwork.picture]]
[[game.artwork.picture.layer]]
entry = "a.png"
END
}
{ cat <<'END'
id = "sample"
[port]
engine = "E"
authors = []
repo = []
installed-file = "x"
[[window-modes]]
id = "tall"
sizes = ["640x480", "960x720"]
[[window-modes]]
id = "wide"
sizes = ["640x480", "960x720", "640x360", "1280x720"]
groups = [2, 2]
END
game ''; cat <<'END'
[game.settings.window-size]
files = ["user/config.yaml"]
format = "yaml"
height = "video.height"
modes = "tall"
[game.data]
missing-msg = "m"
side-by-side = true
editions = [{ id = "win", edition = "Windows" }, { id = "cd", edition = "CD" }, { id = "dos", edition = "DOS" }]
[game.install]
source = "gog-setup"
prerequisites = "p"
prerequisites-short = "p"
setup-folders = [{ holds = "Main Data", in = "win" }]
[[game.install.file]]
edition = "win"
match = ["START.DAT", "Main Data/A.LFD", "Main Data/*.PAC"]
in = "win"
target-folder = "win"
required = true
case = "upper"
[[game.install.file]]
edition = "win"
folder-with = "win/START.DAT"
folder = "VOICE"
target-folder = "win/VOICE"
[[game.install.file]]
edition = "cd"
match = ["A.LFD", "MISSION/*.*"]
in = "cd"
target-folder = "cd"
required = true
case = "upper"
[[game.install.file]]
edition = "cd"
match = "game.gog"
complete = true
target-folder = "cd"
case = "lower"
releases = [{ size = 5 }]
[[game.install.file]]
edition = "dos"
match = "A.LFD"
in = "dos"
target-folder = "dos"
required = true
[[game.install.step]]
do = "place-files"
END
game 'id = "groups"'; cat <<'END'
[game.settings.window-size]
files = ["video.cfg"]
format = "ini"
mode = "resolution"
mode-group = "aspect"
modes = "wide"
[game.data]
missing-msg = "m"
editions = [{ edition = "E", file = "f" }]
END
} > "$T/tree/ports/sample/port.toml"
python3 "$T/tree/tools/titles.py" || no "titles.py"
grep -qF '{ "win/START.DAT", "cd/A.LFD", "dos/A.LFD" }, { "Windows", "CD", "DOS" }' "$T/tree/ports/config/gen/games.inc" ||
    no "a file of each edition"
cd "$T/tree/ports/config"
CC=${CC:-cc}
$CC -O1 -w -o "$T/insttest" tests/insttest.c tr1psx.c -lpthread
cat > "$T/there.c" <<'END'
#include "install.c"
int main(int argc, char **argv)
{
    if (argc == 4 && !strcmp(argv[1], "repair"))
        return copy(argv[2], argv[3], 0, 5) ? 0 : 1;
    unsigned m = 0;
    int n = install_editions(argv[1], argv[2], &m);
    printf("%d %u\n", n, m);
    return 0;
}
END
$CC -O1 -w -I. -o "$T/there" "$T/there.c" tr1psx.c -lpthread
cat > "$T/cfg.c" <<'END'
#include "gamecfg.c"
#include <assert.h>
static void has(const char *file, const char *text)
{
    size_t n;
    char *b = load(file, &n);
    assert(b && !strcmp(b, text));
    free(b);
}
static void write_to(const char *file, const char *text)
{
    FILE *f = fopen(file, "wb");
    assert(f && fputs(text, f) >= 0 && !fclose(f));
}
int main(void)
{
    int w, h;
    assert(gamecfg_read(".", "sample", 0, &w, &h) == 0);
    write_to("user/config.yaml", "height: 1\r\nother:\r\n  height: 600\r\n# video:\r\nvideo:\r\n  # height: 3\r\n    sub: 1\r\n");
    assert(gamecfg_read(".", "sample", 0, &w, &h) == 0 && gamecfg_write(".", "sample", 0, 960, 720) == 0);
    write_to("user/config.yaml", "height: 1\r\nvideo:\r\n  modern: true\r\n  deep:\r\n    height: 7\r\n  height: 480 # saved\r\n"
             "other:\r\n  height: 600\r\n");
    assert(gamecfg_read(".", "sample", 2, &w, &h) == 1 && w == 640 && h == 480);
    assert(gamecfg_write(".", "sample", 0, 1280, 720) == -1);
    assert(gamecfg_write(".", "sample", 0, 960, 720) == 1 && gamecfg_read(".", "sample", 0, &w, &h) == 1 && w == 960);
    has("user/config.yaml", "height: 1\r\nvideo:\r\n  modern: true\r\n  deep:\r\n    height: 7\r\n  height: 720 # saved\r\n"
        "other:\r\n  height: 600\r\n");
    write_to("user/config.yaml", "video:\n  height: 721\n");
    assert(gamecfg_read(".", "sample", 0, &w, &h) == -1);

    write_to("video.cfg", "resolution=1\nfog=2\n");
    assert(gamecfg_read(".", "groups", 0, &w, &h) == 1 && w == 960 && h == 720);
    assert(gamecfg_write(".", "groups", 0, 1280, 1024) == -1);
    for (int i = 0; i < 4; i++) {
        int x = (int[]){ 640, 960, 640, 1280 }[i], y = (int[]){ 480, 720, 360, 720 }[i];
        assert(gamecfg_write(".", "groups", 0, x, y) == 1 && gamecfg_read(".", "groups", 0, &w, &h) == 1 && w == x && h == y);
    }
    has("video.cfg", "resolution=1\nfog=2\naspect=1\n");
    write_to("video.cfg", "resolution=2\naspect=1\n");
    assert(gamecfg_read(".", "groups", 0, &w, &h) == -1);
    return 0;
}
END
$CC -O1 -w -I. -o "$T/cfg" "$T/cfg.c"
D=$T/sample I=$T/install
mkdir -p "$T/tools" "$I" "$D/user"
cd "$D"
"$T/cfg" || no "the window's size"

there() { [ "$("$T/there" sample "$D")" = "3 $1" ] || no "there: $("$T/there" sample "$D"), not $1"; }
plan() { "$T/insttest" "$T" sample sample "$T/tools" "$@" > "$T/plan" || no "insttest"; }
says() { grep -qF -- "$1" "$T/plan" || no "not said: $1"; }
[ "$("$T/there" quake "$D")" = "0 0" ] || no "a game without editions"
there 0
plan; says "complete 0, missing ''"
mkdir -p "$D/win" "$D/cd/MISSION" "$I/cd/mission" "$I/elsewhere"
touch "$D/win/START.DAT" "$I/cd/a.lfd" "$I/elsewhere/start.dat"
there 0                                         # a folder, and a first file, are no edition
plan; says "complete 0, missing 'cd/MISSION/*.*'"   # the unfinished win is in nobody's way
touch "$I/cd/mission/m1.tie"
plan install; says "complete 1, missing ''"
[ -f "$D/cd/MISSION/M1.TIE" ] && [ -f "$I/elsewhere/start.dat" ] || no "where cd's files went"
there 2
# another beside it, unfinished, then whole: the rest of what an install before left
mkdir -p "$I/win/main data"
touch "$I/win/main data/a.lfd"
plan install; says "complete 0, missing 'win/Main Data/*.PAC'"
there 2
touch "$I/win/main data/v.pac"
plan install; says "complete 1, missing ''"
there 3
# one file alone, of its size
rm -r "$D/cd"
printf 1234 > "$I/game.gog"
plan; says "complete 0, missing ''"
printf 12345 > "$I/game.gog"
plan install; says "complete 1, missing ''"
there 3
# Leave a complete image alone. A short one can be repaired from a valid copy.
printf abcde > "$I/game.gog"
plan install; says "plan: 0 files"
[ "$(cat "$D/cd/game.gog")" = 12345 ] || no "replaced a complete CD"
printf longer > "$D/cd/game.gog"
plan install; says "plan: 0 files"
[ "$(cat "$D/cd/game.gog")" = longer ] || no "replaced an unknown edition"
mv "$D/cd/game.gog" "$D/cd/saved"
ln -s missing "$D/cd/game.gog"
plan install; says "plan: 0 files"
[ -L "$D/cd/game.gog" ] || no "replaced a link"
unlink "$D/cd/game.gog"
printf 1 > "$D/cd/game.gog"
there 1
printf bad > "$I/game.gog"
plan install; says "plan: 0 files"
# Simulate a source cut short after the scan.
if "$T/there" repair "$I/game.gog" "$D/cd/game.gog"; then no "accepted a short copy"; fi
[ "$(cat "$D/cd/game.gog")" = 1 ] || no "took a short replacement"
[ -z "$(find "$D/cd" -name 'game.gog.*')" ] || no "left a temporary image"
printf abcde > "$I/game.gog"
plan install; says "state 2"
there 3
[ "$(cat "$D/cd/game.gog")" = abcde ] || no "did not repair the short CD"
# a setup file without the edition's folder: by its own, wherever another lies deeper, and its voices
rm -r "$D/win" "$I"
mkdir "$I"
touch "$I/setup_a.exe" "$I/setup_b.exe"
cat > "$T/tools/innoextract" <<'END'
#!/bin/sh
case "$*" in
*setup_b.exe*) echo '1 START.DAT' ;;
*) printf '1 %s\n' 'Extra/Main Data/a.lfd' 'start.dat' 'Main Data/a.lfd' 'Main Data/v.pac' 'Voice/1/x.voc' 'Extra/Voice/y.voc' ;;
esac
END
chmod +x "$T/tools/innoextract"
plan; says "plan: 4 files"; says "complete 1, missing '', setups 1"
says '  Main Data/a.lfd -> /sample/win/Main Data/A.LFD'
says '  Voice/1/x.voc -> /sample/win/VOICE/1/x.voc'
echo "editions: ok"
