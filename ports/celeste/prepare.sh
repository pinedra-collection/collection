#!/bin/bash
# prepare.sh - Celeste's sound made light for the MiSTer, once, after its game files and its program are installed
# (Pinedra Collection runs it, again after a new install of the game's files; by hand: pinedra/celeste/prepare.sh).
#
# The game's FMOD banks (Content/FMOD/Desktop/*.bank in its data folder: settings.sh's pnd_data) hold Vorbis,
# which FMOD decodes on a thread of its own as the music and the rooms' ambience play: a quarter of a core on
# the MiSTer, measured. fsbfad (this folder's bin/) re-encodes each bank's samples as FMOD's FADPCM, 48 kHz
# samples at 24 kHz, the rate Celeste's sound is mixed at here (FMOD_SDL's PND_FMOD_RATE): about 2 % of that
# core, and the frames 4 to 5 ms shorter in the heavy rooms. The bank's events, names and markers stay as they
# are. Each bank is written beside itself (BANK.fad), then put in its place (the original removed first: a
# rename over a file leaks space on exFAT); a bank that is FADPCM already is left. About 50 minutes for the
# whole game at 800 MHz, on both cores; room for the largest bank's copy is needed (about 370 MB).
#
# Then the text a size larger: the languages written in Renogare (english, French, German, Italian, Spanish,
# Brazilian Portuguese) at 69 in place of the game's 64, from a face of that size that celfont (bin/) makes from
# the game's 192 one (Content/Dialog/Fonts/renogare69.fnt, renogare69_0.png; a few seconds). CEL_FONT=N another size
# (16 to 192), CEL_FONT=64 the game's own.
#
# Then the textures as the port shows them (most at half their size) in one file, textures.pnd in the data folder, 59 MB:
# from the game's own files the start had to unpack 1 GB of pixels before its first picture (28 s), from this one each
# texture comes at its first use. And the picture shown while the game starts, splash.raw. Without either the game
# runs all the same, slower to start, so a failure here is only noted (textures.log). Some minutes, on both cores.
#
# Pinedra Collection shows the lines printed here as its progress (pinedra_engine.py, prepare): first "expect N", the
# lines to come, then one line a step, 94 for the sound by the samples done, the rest for the text and the textures.
# When something fails, the last line says what, and the status is 1. The engine runs this with sh, which is bash in its
# POSIX mode on the MiSTer: arrays work, <( ) does not.
cd "$(dirname "$0")"
PKG=$PWD
# CEL_DATA names another data folder (tests)
if [ -n "$CEL_DATA" ]; then
    D=$CEL_DATA
else
    [ -f /media/fat/pinedra/settings.sh ] && . /media/fat/pinedra/settings.sh "${PND_GAME:-celeste}"
    D=${pnd_data:-$PKG}
fi
B=$D/Content/FMOD/Desktop
export LD_LIBRARY_PATH="$PKG/lib"
FSBFAD=$PKG/bin/fsbfad
fail() { echo "$*"; exit 1; }
font() {
    "$PKG/bin/celfont" "$D/Content" "${CEL_FONT:-69}" > /dev/null 2> "$D/.celfont.log" ||
        fail "couldn't size the text: $(tail -n 1 "$D/.celfont.log")"
    rm -f "$D/.celfont.log"
}
textures() {
    T=$D/textures.pnd
    rm -f "$T.part"
    "$PKG/bin/celtex" splash "$D/Content" "$D/splash.raw" 2> "$D/textures.log" || rm -f "$D/splash.raw"
    # (made by this version, and nothing of the game's newer)
    if "$PKG/bin/celtex" version "$T" &&
       [ -z "$(find "$D/Content/Graphics" -name '*.data' -newer "$T" 2> /dev/null | head -n 1)" ]; then
        rm -f "$D/textures.log"; return
    fi
    rm -f "$T"          # an older version's: the game doesn't read it
    if "$PKG/bin/celtex" "$D/Content" "$T" 2 2>> "$D/textures.log"; then rm -f "$D/textures.log"; else rm -f "$T" "$T.part"; fi
}
[ -d "$B" ] || fail "no Content/FMOD/Desktop in $D"
[ -x "$FSBFAD" ] || fail "no $FSBFAD"
rm -f "$B"/*.bank.fad "$B"/*.bank.fad.part*      # a conversion stopped before its end

# the banks still Vorbis, and the work they hold
banks=() weights=() total=0 largest=0
for b in "$B"/*.bank; do
    set -- $("$FSBFAD" weight "$b" 2> /dev/null)
    codec=$1 w=$2
    [ "$codec" = vorbis ] || continue
    banks+=("$b") weights+=("$w")
    total=$((total + w))
    sz=$(stat -c %s "$b")
    [ "$sz" -gt "$largest" ] && largest=$sz
done
n=${#banks[@]}
last_steps() { font; echo "the text"; textures; echo "the textures"; sync; }
[ "$n" -gt 0 ] || { echo "expect 2"; last_steps; exit 0; }
free=$(df -k "$B" 2> /dev/null | awk 'NR == 2 { print $4 }')
[ -n "$free" ] && [ $((free * 1024)) -lt $((largest + (32 << 20))) ] &&
    fail "not enough room on the drive: $(( (largest >> 20) + 32 )) MB needed beside the largest bank, $((free >> 10)) MB free"

base=0 step=0 STEPS=94                            # (step: the lines printed so far)
to() { while [ "$step" -lt "$1" ]; do step=$((step + 1)); echo "sound $step"; done; }
echo "expect $((STEPS + 2))"
for ((i = 0; i < n; i++)); do
    b=${banks[i]}
    end=$(((base + weights[i]) * STEPS / total))
    # the converter's own lines ("progress DONE TOTAL") into steps, the bank's last ones at its end
    "$FSBFAD" convert "$b" "$b.fad" 2 2> "$B/.fsbfad.log" | {
        while read -r what d t; do [ "$what" = progress ] && to $(((base + d) * STEPS / total)); done
        to $end
    }
    rc=${PIPESTATUS[0]} step=$end
    if [ "$rc" = 3 ]; then rm -f "$b.fad"; base=$((base + weights[i])); continue; fi
    if [ "$rc" != 0 ] || [ ! -s "$b.fad" ]; then
        rm -f "$b.fad" "$b.fad".part*
        fail "couldn't convert $(basename "$b"): $(tail -n 1 "$B/.fsbfad.log")"
    fi
    rm -f "$b" && mv "$b.fad" "$b" || fail "couldn't put $(basename "$b") in place"
    base=$((base + weights[i]))
done
rm -f "$B/.fsbfad.log"
last_steps
