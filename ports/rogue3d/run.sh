#!/bin/bash
cd "$(dirname "$0")" || exit 1
program=$PWD/rogue3d
export LD_LIBRARY_PATH=/media/fat/pinedra/lib
. /media/fat/pinedra/settings.sh rogue3d mister-video.cfg '^resolution=[0-6]$'
[ "$pnd_data_ok" ] && cd "$pnd_data" || exit 1
if [ "$(stat -c %s DATA.HDR 2>/dev/null)" != 96 ] || [ "$(stat -c %s DATA.DAT 2>/dev/null)" != 31670192 ]; then
    echo "Rogue Squadron 3D needs DATA.HDR and DATA.DAT from GOG 2.0.0.3 in $PWD" >&2
    exit 1
fi
if [ ! -x "$program" ]; then
    echo "Missing or non-executable $program. Reinstall Rogue Squadron 3D from Pinedra Collection." >&2
    exit 1
fi
if [ "${1:-}" = --check-installation ]; then
    echo "Rogue Squadron 3D game files found in $PWD"
    exit 0
fi
unset RS64_CAPTURE
export PND_SOA_SCISSOR="${PND_SOA_SCISSOR:-cull}"
export PND_AUDIO_CORE="${PND_AUDIO_CORE:-1}"
export PND_FRAMES_AHEAD="${PND_FRAMES_AHEAD:-1}"
if grep -qs '^profile=2$' mister-video.cfg; then
    export PND_STATS="${PND_STATS:-120}"
fi
if [ -z "$pnd_keep" ]; then
    case "${pnd_w}x${pnd_h}" in
        720x540|800x600|960x720|1024x768|1280x960|1440x1080|640x360|960x540|1280x720|1920x1080|640x400|960x600|1280x800|1600x1000) export PND_MODE="${pnd_w}x${pnd_h}" ;;
        *) export PND_MODE=640x480 ;;
    esac
    set -- --resolution "$PND_MODE" "$@"
fi
exec "$program" "$@"
