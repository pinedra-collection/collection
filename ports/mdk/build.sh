#!/bin/bash
# MDK SDL for the Collection runtime. Only the player's data is needed on the card.
set -euo pipefail
HERE=$(cd "$(dirname "$0")" && pwd)
mkdir -p "$1"
W=$(cd "$1" && pwd)
PIN=367cc6fcddf34de3195a0ece71a010deb06820fd
test -f "$W/runtime/lib/libGL.so.1" || { echo "Run the top-level build.sh WORKDIR mdk first"; exit 1; }

# Zig's libc++ provides C++20 std::format, missing from bullseye's GCC 10.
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

[ -d "$W/mdk-sdl/.git" ] ||
    git clone -q --branch main --single-branch --no-checkout https://github.com/asturur/mdk-sdl.git "$W/mdk-sdl"
# Apply patches to an export. Never clean a developer's checkout.
D=$(mktemp -d "$W/mdk-build.XXXXXX")
trap 'rm -rf "$D"' EXIT
mkdir "$D/mdk-sdl"
git -C "$W/mdk-sdl" archive "$PIN" | tar xf - -C "$D/mdk-sdl"
for patch in "$HERE"/*.patch; do
    (cd "$D/mdk-sdl" && GIT_CEILING_DIRECTORIES="$D" git apply --no-index "$patch")
done
cp "$HERE"/{armhf.cmake,CMakeLists.txt} "$D/"
docker run --rm --network none -u "$(id -u):$(id -g)" -e HOME=/tmp -e WHEEL="$wheel" \
    -e JOBS="${JOBS:-4}" -v "$W:/w" -w "/w/${D##*/}" pinedra-arm bash -ec '
    unzip -q "/w/$WHEEL" "ziglang/*"
    export ZIG="$PWD/ziglang/zig" ZIG_TARGET=arm-linux-gnueabihf.2.31 ZIG_GLOBAL_CACHE_DIR=/w/mdk-zig-cache
    chmod +x "$ZIG"
    cmake -S . -B obj -DCMAKE_TOOLCHAIN_FILE="$PWD/armhf.cmake" -DCMAKE_BUILD_TYPE=Release
    cmake --build obj -j "$JOBS"
    arm-linux-gnueabihf-readelf -d obj/mdk | grep NEEDED
    # libcurl was loaded at runtime, so the ELF dependency list alone cannot catch it.
    if LC_ALL=C grep -aEq "libcurl|curl_easy_|Real-ESRGAN|download-test|upscale-textures|upscaler_url" obj/mdk; then
        echo "Unexpected desktop download code in MDK" >&2
        exit 1
    fi
'
O=$W/mdk-mister
mkdir -p "$O"
install -m 755 "$D/obj/mdk" "$HERE/run.sh" "$O/"
install -m 644 "$HERE/VERSION" "$D/mdk-sdl/LICENSE" "$O/"
install -m 644 "$D/mdk-sdl/third_party/libdeflate/COPYING" "$O/LICENSE.libdeflate"
install -m 644 "$D/mdk-sdl/third_party/miniz/LICENSE" "$O/LICENSE.miniz"
install -m 644 "$HERE/LICENSE.json.txt" "$O/"
for lib in libcxx libcxxabi libunwind; do
    install -m 644 "$D/ziglang/lib/$lib/LICENSE.TXT" "$O/LICENSE.$lib"
done
