#!/bin/bash
set -euo pipefail
src=$1
work=$2
x=$src/engine
case ${3:-dos} in
    dos)  obj=build/obj; gl=OFF; out=$work/openxw-mister ;;
    collection) obj=build/gl98; gl=ON; out=$work/openxw-mister ;;
    gl98) obj=build/gl98; gl=ON; out=$work/openxw-gl98-mister ;;
    *) echo "Expected collection, dos or gl98" >&2; exit 2 ;;
esac
docker run --rm --network none -u "$(id -u):$(id -g)" -e HOME=/tmp -e OBJ="$obj" -e GL98="$gl" -e JOBS="${JOBS:-4}" \
    -v "$src:/w" -v "$work/runtime:/w/build/runtime:ro" -w /w pinedra-arm bash -ec '
    cmake -S port -B "$OBJ" -DXW_GL98="$GL98" -DXW_DRIVER= -DXW_DIAGNOSTIC=OFF -DCMAKE_TOOLCHAIN_FILE=/w/port/arm.cmake -DCMAKE_BUILD_TYPE=Release
    cmake --build "$OBJ" -j "$JOBS"
    arm-linux-gnueabihf-strip $OBJ/openxw $OBJ/libxw_io.so
    arm-linux-gnueabihf-readelf -d $OBJ/openxw $OBJ/libxw_io.so | grep NEEDED
    # Exporting static SDL3 symbols would interpose on the runtime SDL2 ABI.
    if arm-linux-gnueabihf-nm -D $OBJ/openxw | grep " SDL_"; then exit 1; fi
'
mkdir -p "$out/resources/aeron"
install -m 755 "$src/$obj/openxw" "$src/$obj/libxw_io.so" "$(dirname "$0")/run.sh" "$out/"
install -m 644 "$(dirname "$0")/VERSION" "$x/LICENSE" "$out/"
install -m 644 "$x/aeron/third_party/libyaml/License" "$out/LICENSE.libyaml"
install -m 644 "$x/src/imuse/third_party/nuked-opl3-fast/LICENSE" "$out/LICENSE.opl3"
install -m 644 "$src/build/SDL/LICENSE.txt" "$out/LICENSE.SDL3"
install -m 644 "$x/aeron/config/scene3d_defaults.yaml" "$out/resources/aeron/"
if [ "$gl" = ON ]; then
    # Standalone builds use a separate data folder. Collection supplies its own shortcut.
    game=openxw
    mode=640x480
    if [ "$3" = gl98 ]; then game=openxw-gl98; mode=960x720; fi
    sed -e "s/PND_GAME:-openxw}/PND_GAME:-$game}/" -e "s/PND_MODE=640x480/PND_MODE=$mode/" "$(dirname "$0")/run.sh" > "$out/run.sh"
    if [ "$3" = collection ]; then
        sed '/^export XW_DATA/i\
export XW_CRT_DEFAULT=1
' "$out/run.sh" > "$out/run.sh.tmp"
        cat "$out/run.sh.tmp" > "$out/run.sh"
        rm -f "$out/run.sh.tmp"
    fi
    edition=(-e 's/resolution_index: 2/resolution_index: 3/')
else
    edition=(-e 's/update_rate: unlocked/update_rate: native/' -e 's/version: xw98/version: xw94/g' -e 's/arrangement: windows/arrangement: gmid/')
fi
sed "${edition[@]}" -e 's/hdr_output: true/hdr_output: false/' \
    -e '/^# Flight starts in modern mode/d' "$x/resources/config.yaml" > "$out/resources/config.yaml"

if [ "$gl" = ON ]; then
    # Remove obsolete outputs left by an incremental dual-launcher build.
    rm -f "$out/run93.sh" "$out/shortcuts/OpenXW 1993.mgl" "$out/shortcuts/OpenXW 1998.mgl"
    mkdir -p "$out/resources-both/aeron"
    cp "$out/resources/aeron/scene3d_defaults.yaml" "$out/resources-both/aeron/"
    sed 's/arrangement: windows/arrangement: adlb/' "$out/resources/config.yaml" >"$out/resources-both/config.yaml"
    if [ "$3" = gl98 ]; then
        mkdir -p "$out/shortcuts"
        install -m 644 "$(dirname "$0")"/mister/*.mgl "$(dirname "$0")"/mister/openxw-gl98.txt "$out/shortcuts/"
    fi
    mkdir -p "$out/resources94/aeron"
    cp "$out/resources/aeron/scene3d_defaults.yaml" "$out/resources94/aeron/"
    sed -e 's/update_rate: unlocked/update_rate: native/' -e 's/version: xw98/version: xw94/g' \
        "$out/resources-both/config.yaml" >"$out/resources94/config.yaml"
    mkdir -p "$out/resources93/aeron"
    install -m 644 "$x/aeron/config/scene3d_defaults.yaml" "$out/resources93/aeron/"
    sed -e 's/update_rate: unlocked/update_rate: native/' -e '/^frontend:/,/^flight:/s/version: xw98/version: xw94/' \
        -e '/^flight:/,/^paths:/s/version: xw98/version: xw93/' \
        -e 's/arrangement: windows/arrangement: adlb/' -e 's/skip_intro: false/skip_intro: true/' \
        "$out/resources/config.yaml" > "$out/resources93/config.yaml"
fi
