#!/bin/bash
# run.sh - the checks of the patches that need no MiSTer, no build and no game data: the functions are taken out of the
# patches (their added lines) and compiled for this computer.
set -euo pipefail
cd "$(dirname "$0")"
T=$(mktemp -d); trap 'rm -rf "$T"' EXIT
added() {   # patch, first line's pattern, last line's pattern
    sed -n "/^+$2/,/^+$3/s/^+//p" "../$1"
}
{ sed -n 's/^+\(#define GL12_FOG_STEPS\)/\1/p' ../01-gl12-fast-path.patch
  added 01-gl12-fast-path.patch 'static inline int gl12_fog_at_corners' '}'; } > "$T/fog.h"
added 04-game-loop-mixer.patch 'static size_t cd_resampled' '}' > "$T/cd_resampled.inc"
{ sed -n 's/^+\(#define VRAM_[SF]\)/\1/p' ../06-powervr2.patch
  added 06-powervr2.patch 'static void \*grow(' '}'
  added 06-powervr2.patch 'typedef struct { uint32_t off, size, frame; int state; } vblock' 'static void twiddle('
  added 06-powervr2.patch 'static void twiddle(' '}' | sed 1d; } > "$T/vr2.inc"
cc -O2 -Wall -DFOG_FN="\"$T/fog.h\"" test_vertex_fog.c -o "$T/fog" -lm
cc -O2 -Wall -I"$T" test_cd_rate.c -o "$T/rate" -lm
cc -O2 -Wall -Wno-unused -DVR2_FN="\"$T/vr2.inc\"" test_vr2_textures.c -o "$T/vr2" -lm
"$T/fog"
"$T/rate"
"$T/vr2"
echo "PASS"
