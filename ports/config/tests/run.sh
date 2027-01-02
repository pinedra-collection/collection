#!/bin/bash
# run.sh - Pinedra Collection's host tests, on a PC with a C compiler (CC, cc without): the Frame rate's and
# the Resolution's offers (hztest, restest), GitHub's answers for a latest release (ghreltest), the background
# check's reading of /proc (bgtest), the fade bands' cuts (fadetest), the dates that bring a theme (seasontest), the
# games' order and favorites (listtest), when the install folder is read again (looktest), the playing time the daemon counts (played), a
# screen on its side (turntest), the add-on lists (addons_test), the titles' own tests (ports/NAME/*_test.sh: their
# install rules), game files on a USB drive (usb_install), the pins, the daemon's and the engine
# script's parts, what tools/titles.py makes (titles), editions side by side (editions), the
# pictures (artfmt, scaletest, with STB=DIR's stb_image.h and stb_image_write.h, else a checkout at build.sh's pin,
# which needs git), a Godot game's music (godottest, with stb too: its stb_vorbis.c decodes the Ogg file made, where
# STB has one). Status 0 when every test passes. A test by itself: tools/titles.py first, then the test.
#
# Not here: arttest, gdtest and musictest are tools for real game files and discs (see their headers).
cd "$(dirname "$0")/.." || exit 1
../../tools/titles.py || exit 1          # the tables' rows (gen/), which the sources include
T=$(mktemp -d "${TMPDIR:-/tmp}/collection-tests.XXXXXX")
trap 'rm -rf "$T"' EXIT
CC=${CC:-cc}
fail=0
run() {
    local name=$1
    shift
    if "$@" > "$T/$name.log" 2>&1; then
        echo "ok      $name"
    else
        echo "FAILED  $name"
        tail -n 20 "$T/$name.log" | sed 's/^/        /'
        fail=1
    fi
}
run hztest sh -c "$CC -std=gnu11 -Wall -Wextra -o '$T/hztest' tests/hztest.c && '$T/hztest'"
run restest sh -c "$CC -std=gnu11 -Wall -Wextra -o '$T/restest' tests/restest.c && '$T/restest'"
run ghreltest sh -c "$CC -std=gnu11 -Wall -Wextra -o '$T/ghreltest' tests/ghreltest.c && '$T/ghreltest'"
run bgtest sh -c "$CC -std=gnu11 -Wall -Wextra -pthread -o '$T/bgtest' tests/bgtest.c && '$T/bgtest'"
run fadetest sh -c "$CC -std=gnu11 -Wall -Wextra -o '$T/fadetest' tests/fadetest.c fade.c -lm && '$T/fadetest'"
run padtest sh -c "$CC -std=gnu11 -Wall -Wextra -o '$T/padtest' tests/padtest.c padnames.c && '$T/padtest'"
run entry_mra bash tests/entry_mra.sh
run seasontest sh -c "$CC -std=gnu11 -Wall -Wextra -o '$T/seasontest' tests/seasontest.c season.c && '$T/seasontest'"
mkdir -p "$T/lists"
run listtest sh -c "$CC -std=gnu11 -Wall -Wextra -o '$T/listtest' tests/listtest.c gamelist.c && '$T/listtest' '$T/lists'"
mkdir -p "$T/look"
run looktest sh -c "$CC -std=gnu11 -w -o '$T/looktest' tests/looktest.c tr1psx.c -lpthread && '$T/looktest' '$T/look'"
run turntest sh -c "$CC -std=gnu11 -Wall -Wextra -o '$T/turntest' tests/turntest.c -lm && '$T/turntest'"
run addons_test bash tests/addons_test.sh
# the titles' own (ports/NAME/*_test.sh: install, prepare)
for t in ../*/*_test.sh; do
    n=${t#../}
    n=${n%_test.sh}
    run "${n/\//_}" bash "$t"
done
run usb_install bash tests/usb_install.sh
run proxy bash tests/proxy.sh
run pilotwings64_display sh ../pilotwings64/test-display.sh
run pinned bash tests/pinned.sh
run sgd_storage bash tests/sgd_storage.sh
run pins bash tests/pins.sh
run played bash tests/played.sh
run prepare bash tests/prepare.sh
run gog_language bash tests/gog_language.sh
run core_interface bash tests/core_interface.sh
run tag_off bash tests/tag_off.sh
run position bash tests/position.sh
run osd_lines bash tests/osd_lines.sh
run gpu_trial bash tests/gpu_trial.sh
run start_failed bash tests/start_failed.sh
run right_core bash tests/right_core.sh
run shots bash tests/shots.sh
run engine_db bash tests/engine_db.sh
run self_update bash tests/self_update.sh
run startup_line bash tests/startup_line.sh
run title_lists bash tests/title_lists.sh
run titles bash tests/titles.sh
run editions bash tests/editions.sh
if [ -z "${STB:-}" ]; then
    pin=$(sed -n 's/^STB=\([0-9a-f]*\).*/\1/p' build.sh)
    git clone -q https://github.com/nothings/stb.git "$T/stb" && git -C "$T/stb" checkout -q "$pin" && STB=$T/stb
fi
if [ -n "${STB:-}" ]; then
    run artfmt sh -c "$CC -O1 -I '$STB' -o '$T/artfmt' tests/artfmt.c gdrom.c -lm && '$T/artfmt' '$T/artfmt.d'"
    run scaletest sh -c "$CC -O1 -I '$STB' -o '$T/scaletest' tests/scaletest.c gdrom.c -lm && '$T/scaletest'"
    # a Godot game's music: with the checkout's stb_vorbis.c the Ogg file made is decoded too
    V=
    [ -f "$STB/stb_vorbis.c" ] && V=-DGDT_VORBIS
    run godottest sh -c "$CC -O1 -I '$STB' $V -o '$T/godottest' tests/godottest.c -lm && '$T/godottest' '$T/godottest.d'"
else
    echo "FAILED  artfmt: no stb (STB=DIR)"
    fail=1
fi
exit $fail
