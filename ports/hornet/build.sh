#!/bin/bash
# build.sh - The program of the games of Konami's Hornet board, which those games share (ports/launcher/shared.txt):
# compiled from its own repository at the commit below, in the pinedra-arm image.
#
#     ports/hornet/build.sh WORKDIR
#
# Out: WORKDIR/hornet-mister/ with gradius4 (the program, for all of the games), start.sh, prepare.sh, roms.py,
# eeprom/ (the boards' default settings memory, from the port's repository), VERSION and the licences, for
# /media/fat/pinedra/hornet/ on the MiSTer. No game ROMs go in.
set -e
HERE=$(cd "$(dirname "$0")" && pwd)
mkdir -p "$1"
W=$(cd "$1" && pwd)
REPO=https://github.com/ppriest/konamihornet-pinedra.git
COMMIT=c7643a1d111b15d3d725f5972b8ed0f19de5c43d
S=$W/hornet-src
[ -d "$S/.git" ] || git clone -q "$REPO" "$S"
git -C "$S" cat-file -e "$COMMIT^{commit}" 2> /dev/null || git -C "$S" fetch -q origin
git -C "$S" checkout -q -f "$COMMIT"
docker run --rm --network none -u "$(id -u):$(id -g)" -v "$S:/w" -w /w pinedra-arm bash -e -c '
F="-O3 -g -marm -mcpu=cortex-a9 -mfpu=neon -mfloat-abi=hard -std=gnu11 -Isrc/sound -Isrc/m68k -Isrc/host -Isrc/splash -DPORT_VERSION=\\\"20270101\\\""
O=/w/build/collection; rm -rf $O; mkdir -p $O
{
    printf "%s -w\n" src/m68k/m68kcpu.c src/m68k/m68kops.c src/sound/fast68k.c
    printf "%s -Wall\n" src/sound/{board,pcm,sound,resample}.c src/machine/{machine,x76f041,adc12138,gn676_lan,gn680_guns}.c \
        src/ppc/{interp,dynarec}.c src/host/{link,cg,tv}.c src/port/{port,input,overlay,main}.c src/splash/{gl,play}.c
} | xargs -P 8 -L 1 sh -c "arm-linux-gnueabihf-gcc $F \$2 -c \$1 -o $O/\$(basename \$1 .c).o" sh
arm-linux-gnueabihf-gcc -static -marm -mcpu=cortex-a9 -mfpu=neon -mfloat-abi=hard -o $O/gradius4 $O/*.o -lm -lpthread
arm-linux-gnueabihf-strip $O/gradius4
'
O=$W/hornet-mister
rm -rf "$O"
mkdir -p "$O"
install -m 755 "$S/build/collection/gradius4" "$HERE/start.sh" "$HERE/prepare.sh" "$O/"
cp "$HERE/roms.py" "$HERE/VERSION" "$O/"
mkdir "$O/eeprom"
cp "$S"/eeprom/{gradius4,nbapbp,terabrst,thrilldgeu}.eeprom "$O/eeprom/"
cp "$S/COPYING" "$S/NOTICE.md" "$S/src/port/LICENSE-DejaVu.txt" "$O/"
cp "$S/src/m68k/readme.txt" "$O/LICENSE-Musashi.txt"
ls -l "$O"
