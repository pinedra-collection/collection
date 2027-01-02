#!/bin/sh
cd "$(dirname "$0")" || exit 1
pkg=$PWD
export LD_LIBRARY_PATH=/media/fat/pinedra/lib
if [ -f /media/fat/pinedra/settings.sh ]; then
    . /media/fat/pinedra/settings.sh "${PND_GAME:-urusei}"
fi
[ "${pnd_data_ok-1}" ] || exit 1
cd "$pkg" || exit 1
export PND_MODE="${PND_MODE:-640x480}" PND_VSYNC="${PND_VSYNC-1}"
export SDL_AUDIODRIVER="${SDL_AUDIODRIVER:-mraudio}"
if [ "$SDL_AUDIODRIVER" = mraudio ]; then
    export PND_AUDIO_MS="${PND_AUDIO_MS:-22}"
fi
export UY_DATA_DIR="${pnd_data:-/media/fat/games/pinedra/urusei}"
zip=$UY_DATA_DIR/Urusei-Yatsura-Koi-no-Survival-Birthday_FM-7_JA_Neo-Kobe-Release.zip
# The same files one by one, as the Neo Kobe FM-7 set's two .7z archives of the game hold
# them. Collection's install takes them out, and they lie in the data folder by their own names.
neo="$UY_DATA_DIR/Urusei Yatsura - Koi no Survival Birthday (FM77AV)"
neo_ok() {
    sha256sum -c - >/dev/null 2>&1 <<EOF
94a6e080a250845a9f606382087e2650863e3b3c04a719852c476d0e3429be50  $neo (Disk 1).d77
309b1d5dc1b407a028cd631762dd620f1e4169d832876dac838c3b10a30df6d5  $neo (Disk 2).d77
0ef99a479db05916f9711ab404a2357c1d3edc626aa3c194d43c4bc1ba0e2044  $neo (Disk 3).d77
e3c364bf01692d2d32098915cdaa8346cde8eaaf9b2a60fe9108175a47f45233  $neo (manual).pdf
eb50fc35a03401d8271feb5e2399b830084c6bcd1f95add90b139e69d08d81d9  $neo (map).pdf
EOF
}
[ -x ./opening ] || { echo "Install the Urusei Yatsura port in Pinedra Collection first." >&2; exit 1; }
if echo "728fa296d3da4b44a4eff6f4fb8d3b5979736fa55b9b0331c433956885dd03d0  $zip" | sha256sum -c - >/dev/null 2>&1; then
    from=zip
elif neo_ok; then
    from=neo
else
    echo "Missing or incompatible game. Install the original FM-7 Neo Kobe ZIP, or the game's [FD] and [extras] archives from the Neo Kobe FM-7 set." >&2
    exit 1
fi
tmp=$(mktemp -d /tmp/urusei.XXXXXX) || exit 1
trap 'rm -rf "$tmp"' EXIT
trap 'exit 1' HUP INT TERM
extract() {
    if [ "$from" = zip ]; then
        unzip -p "$zip" "*/Urusei Yatsura - Koi no Survival Birthday (FM77AV) ($1).$2" > "$tmp/$3.$2"
    else
        cp "$neo ($1).$2" "$tmp/$3.$2"
    fi &&
        [ -s "$tmp/$3.$2" ] || { echo "Could not extract $1 from the FM-7 archive." >&2; exit 1; }
}
for n in 1 2 3; do extract "Disk $n" d77 "$n"; done
for doc in manual map; do extract "$doc" pdf "$doc"; done
./opening --show "$tmp/1.d77" "$tmp/2.d77" "$tmp/3.d77" "$tmp/manual.pdf" "$tmp/map.pdf"
