#!/bin/bash
set -euo pipefail
here=$(cd "$(dirname "$0")" && pwd)
W=$(cd "$1" && pwd)
work=$W/forsaken-build
mkdir -p "$work"
checkout() {
    local path=$work/$1
    if [ ! -d "$path/.git" ]; then git init -q "$path"; fi
    if ! git -C "$path" cat-file -e "$3^{commit}" 2>/dev/null; then
        git -C "$path" fetch --depth 1 "https://github.com/$2.git" "$3"
    fi
    git -C "$path" checkout -q --detach "$3"
}
checkout src ForsakenX/forsaken 5b248702ae922c29f11435a3747a2479539440d2
checkout libs ForsakenX/forsaken-libs fa51e42e1dad31f3745d787cb04338fbd32fa44e
checkout unshield twogood/unshield 871c2bf9a5694e694abeeeceb034a687fd29b243
# A new source directory each build keeps the cached checkouts unmodified.
build=$(mktemp -d "$work/build.XXXXXX")
git -C "$work/src" archive HEAD | tar xf - -C "$build"
for patch in engine controls; do
    patch -d "$build" -p1 -s -f < "$here/$patch.patch"
done
docker run --rm --network none -v "$W:/w" -v "$here:/port:ro" \
    -w /w/forsaken-build pinedra-arm bash /port/arm.sh "${build##*/}"
# Draft review only. CI packs every *-mister directory for download.
# Test the full build but keep engine files out of published artifacts
# pending review of ForsakenX's original-code notice.
test -x "$build/package/projectx"
out=$W/forsaken-mister
mkdir -p "$out"
cp "$here/README.md" "$out/"
if [ "${FORSAKEN_LOCAL_BUILD:-0}" = 1 ]; then
    cp -R "$build/package/." "$out/"
    cp "$here/prepare.sh" "$here/prepare-disc.py" "$out/"
elif [ -e "$out/projectx" ] || [ -d "$out/scripts" ]; then
    echo 'Use a clean work directory for the review build.' >&2
    exit 1
fi
