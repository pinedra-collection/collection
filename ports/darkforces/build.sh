#!/bin/bash
# The Force Engine for the shared Pinedra runtime.
set -euo pipefail
HERE=$(cd "$(dirname "$0")" && pwd)
mkdir -p "$1"
W=$(cd "$1" && pwd)
PIN=fed01be97682e70aa75f78a2d07f81946273699d
test -f "$W/runtime/lib/libGL.so.1" || { echo "Run the top-level build.sh WORKDIR darkforces first"; exit 1; }

# Use the same pinned ARMv7 cross compiler as MDK.
# Use the Linux wheel matching the Docker host. Nothing from Python runs on MiSTer.
arch=$(docker run --rm pinedra-arm uname -m)
case "$arch" in
    x86_64)
        path=3e/ed/7b79023aa27ceb5d461ecf761181e7c33c57bbc1a6256a39535d1c7083d2
        tag=manylinux_2_12_x86_64.manylinux2010_x86_64.musllinux_1_1_x86_64
        sha=9fcda73f62b851dd72a54b710ad40a209896db14cfb13649e62191243556342b ;;
    aarch64)
        path=7e/ed/d6663a5e52c504944d578b9e0bfcb7857f292803bcd09ebe0d10fe2b293d
        tag=manylinux_2_17_aarch64.manylinux2014_aarch64.musllinux_1_1_aarch64
        sha=e27d409812b11e0fb89ed0200cf2e55b6464d43f9461553104e4a4f9a94a1fd5 ;;
    *) echo "Unsupported build host: $arch" >&2; exit 1 ;;
esac
wheel=ziglang-0.16.0-py3-none-$tag.whl
if [ ! -f "$W/$wheel" ]; then
    curl -fsSL -o "$W/$wheel.part" "https://files.pythonhosted.org/packages/$path/$wheel"
    mv "$W/$wheel.part" "$W/$wheel"
fi
echo "$sha  $W/$wheel" | sha256sum -c --quiet

# Export the exact revision without changing a cached checkout.
src=$W/darkforces-tfe
if [ ! -d "$src/.git" ]; then
    git clone --quiet --single-branch --branch pinedra-mister --no-checkout \
        https://github.com/asturur/TheForceEngine.git "$src"
fi
git -C "$src" cat-file -e "$PIN^{commit}" 2>/dev/null || git -C "$src" fetch origin "$PIN"
D=$(mktemp -d "$W/darkforces-build.XXXXXX")
trap 'rm -rf "$D"' EXIT
git -C "$src" archive "$PIN" | tar xf - -C "$D"
docker run --rm --network none -u "$(id -u):$(id -g)" -e HOME=/tmp -e WHEEL="$wheel" \
    -e JOBS="${JOBS:-4}" -v "$W:/w" -w "/w/${D##*/}" pinedra-arm bash -ec '
    unzip -q "/w/$WHEEL" "ziglang/*"
    export ZIG="$PWD/ziglang/zig" ZIG_GLOBAL_CACHE_DIR=/w/darkforces-zig-cache
    chmod +x "$ZIG"
    cmake -S . -B obj -DCMAKE_TOOLCHAIN_FILE="$PWD/port/armhf.cmake" -DCMAKE_BUILD_TYPE=Release \
        -DPINEDRA_SDK=/w/runtime -DTFE_GPU_3D=ON -DENABLE_SYSMIDI=OFF
    cmake --build obj --target tfe -j "$JOBS"
    arm-linux-gnueabihf-readelf -d obj/darkforces-mister | grep NEEDED
    LC_ALL=C grep -aqF "Pinedra 3D:" obj/darkforces-mister
'
O=$W/darkforces-mister
mkdir -p "$O"
install -m 755 "$D/obj/darkforces-mister" "$HERE/run.sh" "$O/"
install -m 644 "$HERE/VERSION" "$D/LICENSE" "$D/port/licenses/"COPYING* "$O/"
install -m 644 "$D/port/imgui/LICENSE.txt" "$O/LICENSE.imgui"
for lib in libcxx libcxxabi libunwind; do
    install -m 644 "$D/ziglang/lib/$lib/LICENSE.TXT" "$O/LICENSE.$lib"
done
for dir in Captions ExternalData Fonts UI_Images UI_Text; do
    cp -R "$D/TheForceEngine/$dir" "$O/"
done
