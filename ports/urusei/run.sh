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
[ -x ./opening ] || { echo "Install the Urusei Yatsura port in Pinedra Collection first." >&2; exit 1; }
if ! echo "728fa296d3da4b44a4eff6f4fb8d3b5979736fa55b9b0331c433956885dd03d0  $zip" | sha256sum -c - >/dev/null 2>&1; then
    echo "Missing or incompatible game. Install the original FM-7 Neo Kobe ZIP." >&2
    exit 1
fi
tmp=$(mktemp -d /tmp/urusei.XXXXXX) || exit 1
trap 'rm -rf "$tmp"' EXIT
trap 'exit 1' HUP INT TERM
extract() {
    unzip -p "$zip" "*/Urusei Yatsura - Koi no Survival Birthday (FM77AV) ($1).$2" > "$tmp/$3.$2" &&
        [ -s "$tmp/$3.$2" ] || { echo "Could not extract $1 from the FM-7 archive." >&2; exit 1; }
}
for n in 1 2 3; do extract "Disk $n" d77 "$n"; done
for doc in manual map; do extract "$doc" pdf "$doc"; done
./opening --show "$tmp/1.d77" "$tmp/2.d77" "$tmp/3.d77" "$tmp/manual.pdf" "$tmp/map.pdf"
