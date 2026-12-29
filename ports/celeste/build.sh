#!/bin/bash
# Celeste for Pinedra Collection: the pin of the program's release.
#
#   build.sh WORKDIR     ->  WORKDIR/celeste-mister/ (run.sh, prepare.sh, VERSION, source.txt)
#
# The program is built in its own repository, https://github.com/gmcnaught/celeste-mister: its build needs the
# game's own assemblies and FMOD's SDK. None of it goes into Pinedra Collection's package; Pinedra Collection
# downloads the release below when a player installs the game, into pinedra/celeste.
set -e
HERE=$(cd "$(dirname "$0")" && pwd)
mkdir -p "$1"
W=$(cd "$1" && pwd)
O=$W/celeste-mister
V=$(cat "$HERE/VERSION")
PKG=celeste-mister-$V.tar.gz
URL=https://github.com/gmcnaught/celeste-mister/releases/download/v$V/$PKG
SHA=17c65aa9776d26d234923327e799533bb244244f05973526e77b7e8d146263eb
if [ ! -f "$W/$PKG" ]; then
    curl -fsSL --retry 2 -m 300 -o "$W/$PKG.part" "$URL"
    echo "$SHA  $W/$PKG.part" | sha256sum -c --quiet
    mv "$W/$PKG.part" "$W/$PKG"
fi
echo "$SHA  $W/$PKG" | sha256sum -c --quiet
rm -rf "$O"
mkdir -p "$O"
install -m 755 "$HERE/run.sh" "$HERE/prepare.sh" "$O/"
cp "$HERE/VERSION" "$O/"
echo "$URL $SHA $(wc -c < "$W/$PKG" | tr -d ' ') unpack" > "$O/source.txt"
cat "$O/source.txt"
