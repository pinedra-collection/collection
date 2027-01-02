#!/bin/bash
# Celeste on Pinedra GPU's core with the OpenGL ES 2 profile (its shortcut loads that core: cores.txt's fourth field).
# Arguments go to the game. The game's files, itch.io's Linux download (Celeste.exe, FNA.dll, Content/: Pinedra
# Collection's install checks Celeste.exe's size), lie in the game's data folder (settings.sh's pnd_data,
# /media/fat/games/pinedra/celeste unless Pinedra Collection moved it), its sound converted once by prepare.sh. The
# game keeps its saves and settings in home/Celeste/Saves there, CelestePatches' options (the game's menu,
# Pinedra's graphics presets) in CelestePatches.dat beside them.
#
# The game runs on Mono 6.12 (bin/, mono/) with PndCeleste.exe as its agent, which loads CelestePatches.dll (the
# drawing made fit for the core; PortMaster's patches). Its libraries: lib/ (FNA3D, FAudio, FMOD 1.10 with
# FMOD_SDL, Mono's native ones), Mesa with the profile's driver, which is with the core (pinedra/es2core), and
# Pinedra's SDL2 (pinedra/lib).
cd "$(dirname "$0")"
PKG=$PWD
[ -f /media/fat/pinedra/settings.sh ] && . /media/fat/pinedra/settings.sh "${PND_GAME:-celeste}"
D=${CEL_DATA:-${pnd_data:-$PKG}}                      # CEL_DATA: another data folder (tests)
[ "${pnd_data_ok-1}" ] || exit 1
[ -f "$D/Celeste.exe" ] && [ -f "$D/FNA.dll" ] ||
    { echo "run.sh: no Celeste.exe and FNA.dll in $D (Pinedra Collection's Get the game)" >&2; exit 1; }
export HOME="$D/home" XDG_DATA_HOME="$D/home"
S=$HOME/Celeste/Saves
mkdir -p "$S"
# the first start: the whole screen (the window is the size below), the game's vertical sync off (the driver
# waits for the screen), English until the player picks; CelestePatches' presets as Pinedra's measurements chose
# them (distortion, bloom, lighting, particles off; the dust's edges on; no blur)
[ -f "$S/settings.celeste" ] || printf '%s' '<?xml version="1.0"?><Settings><Version>1.4.0.0</Version><Fullscreen>true</Fullscreen><VSync>false</VSync><Language>english</Language></Settings>' > "$S/settings.celeste"
[ -f "$S/CelestePatches.dat" ] || printf '\0\0\0\0\1\0\1\0\0\0' > "$S/CelestePatches.dat"

ES2=$PKG/../es2core/lib
[ -f "$ES2/swrast_dri.so" ] || { echo "run.sh: the driver of the game's core is not installed ($ES2)" >&2; exit 1; }
export LD_LIBRARY_PATH="$PKG/lib:$ES2:$PKG/../lib" LIBGL_DRIVERS_PATH="$ES2" EGL_PLATFORM=surfaceless \
    LIBGL_ALWAYS_SOFTWARE=1 GALLIUM_DRIVER=pinedra
# (the game's folder too: the agent, in this folder, references Celeste.exe and FNA.dll)
export MONO_PATH="$PKG/mono/lib/mono/4.5:$D" MONO_CFG_DIR="$PKG/mono/etc" MONO_CONFIG="$PKG/mono/etc/mono/config"
# the driver in a thread of its own on the second CPU (the game's thread has the first), the window's last
# enlargement left to the core's scaler, our shaders for the game's effects (CEL_SHADERS, FNA3D's patch).
# The driver's thread at nice -10, the driver's own choice: MiSTer's main program reads the controllers on the same
# CPU, and at -20 it gets 2 % of it instead of a tenth, so presses come late (driver/es2, mf_thread.c). It was -20
# from 0.1.1 on, as the sound's threads there, whose mixing holds it up at -10: chase room 2/10 repeated about 90
# pictures in 20 s instead of 36, but that was before the "in order" flag (src/Pace.cs), and not counted since.
export PND_ES2_THREAD="${PND_ES2_THREAD-1}" PND_ES2_THREAD_NICE="${PND_ES2_THREAD_NICE--10}" PND_ES2_SCALER="${PND_ES2_SCALER-1}" CEL_SHADERS="${CEL_SHADERS-$PKG/shaders}"
# Pinedra Collection's Show FPS: the driver's overlay (the game has no counter), unless Collection's Performance
# overlay is on already: PND_HUD goes over it and would make its Detailed the compact one
if [ "${pnd_fps:-0}" = 1 ] && ! grep -q '^overlay=[12]' /media/fat/pinedra/settings/all.cfg 2> /dev/null; then
    export PND_HUD="${PND_HUD-1}"
fi
# the size: Pinedra Collection's Resolution, the whole screen; the game letterboxes its 16:9 picture in a 4:3 one.
# 640 x 480, the default, is drawn at 320 x 240 and enlarged by the core: the game's world is 320 x 180 pixels
# anyway, and its menus' 3D mountain takes 30 % less time (chapter select: 40 against 56 ms a frame on a MiSTer).
# The CRT visible area (settings.sh: PND_SAFE, and 640 x 480 reduced by it) likewise at 320 x 240 reduced by it,
# which the ES2 driver puts in the middle of a 320 x 240 framebuffer, black around it (driver/es2, mf_frame).
# 240 lines are 240p on a 15 kHz CRT already; with CEL_FULL=1 (640 x 480 drawn itself) PND_240P shows 640 x 240
area() { [ "${PND_SAFE:-0}" -ge 50 ] && [ "$PND_SAFE" -le 99 ] && echo $(( (($1 * PND_SAFE + 50) / 100) & ~1 )) || echo $1; }
w=${pnd_w:-640} h=${pnd_h:-480}
if [ "${CEL_FULL:-0}" != 1 ] && [ "${w}x$h" = 640x480 -o "${w}x$h" = "$(area 640)x$(area 480)" ]; then
    export PND_MODE=$(area 320)x$(area 240)
else
    export PND_MODE=${w}x$h
fi

# Pinedra's start animation, which this core's driver does not play: the core's own program, before the game
[ -f "$PKG/../es2core/splash" ] && "$PKG/../es2core/splash"
# A sign of life: the game's own picture (splash.raw, prepare.sh) while Mono starts. A core just loaded is black until
# a frame is finished, and the game's first comes seconds from here. The game takes the screen over
[ -f "$D/splash.raw" ] && PND_CPU_FORCE=0 "$PKG/bin/splash" "$D/splash.raw" 2> /dev/null &
# the game's textures as the port shows them, in one file (prepare.sh); without it each comes from its own
export CEL_TEXTURES="${CEL_TEXTURES-$D/textures.pnd}"

# The CPUs: the game's thread has the first, the driver's thread the second. CelestePatches moves, by the scene, the
# USB controller's interrupt (dwc2, ~9,000 a second) and every other program (PND_CPU_ISOLATE: daemons, shells, as
# Maldita Castilla's launcher does) to the second CPU in the levels, where the game's thread limits the frame
# (10/j-19 16.2 ms instead of 17.2 for the programs, 21.0 to 18.5 for the interrupt), and gives them back the first
# in the menus, where the driver's thread does. MiSTer's main program stays on the second. All put back as they
# were when the game ends: the masks noted here
export PND_CPU_ISOLATE="${PND_CPU_ISOLATE-1}"
IRQ=$(awk -F: '/dwc2/ { gsub(/ /, "", $1); print $1; exit }' /proc/interrupts 2> /dev/null)
AFF=; [ -n "$IRQ" ] && AFF=$(cat "/proc/irq/$IRQ/smp_affinity" 2> /dev/null)
MASKS=()
for d in /proc/[0-9]*; do
    p=${d#/proc/} c=
    read -r -d '' c < "$d/cmdline" 2> /dev/null
    [ -n "$c" ] || continue                               # the kernel's threads (/proc's files have no size)
    m=$(taskset -p "$p" 2> /dev/null) && MASKS+=("$p:${m##*: }")
done
restore() {
    [ -n "$AFF" ] && echo "$AFF" > "/proc/irq/$IRQ/smp_affinity" 2> /dev/null
    local e
    for e in "${MASKS[@]}"; do taskset -a -p "${e#*:}" "${e%%:*}" > /dev/null 2>&1; done
}
trap restore EXIT
for p in $(pidof MiSTer); do taskset -ap 2 "$p" > /dev/null 2>&1; done

# An error that ends the game: it writes it to errorLog.txt (the newest first) and most of the time ends with status 0,
# which the daemon takes for a player who left. So a file that changed makes the status 1, for the error screen, and
# the error is said again as the log's last line, which that screen shows. Not for an error the game went on after:
# those of its saves (UserIO's Save and Load catch them, the last line of their trace)
ERRLOG=$S/../errorLog.txt
errlog_is() { stat -c '%Y %s' "$ERRLOG" 2> /dev/null; }
game_error() {                  # the newest entry's first line; nothing for one the game went on after
    awk '/^=+$/ && !on { on = 1; next }
         !on { next }
         !NF { if (n) exit; next }
         !n && /^Ver / { next }
         { n++; if (n == 2) what = $0; if (/^ +at /) last = $0 }        # (n 1: the date)
         END { if (what != "" && last !~ /^ +at Celeste\.UserIO\.(Save|Load)[^A-Za-z]/) print what }' "$ERRLOG" 2> /dev/null
}
errlog_was=$(errlog_is)

cd "$D"
ionice -c 2 -n 0 nice -n -10 "$PKG/bin/mono-sgen" --aot-path="$PKG/aot" --agent="$PKG/PndCeleste.exe" Celeste.exe "$@" &
game=$!
trap 'kill $game 2> /dev/null; wait $game; exit 143' TERM INT HUP   # (and then restore)
taskset -p 2 $$ > /dev/null 2>&1                         # this shell only waits
wait $game
status=$?
if [ $status = 0 ] && [ "$(errlog_is)" != "$errlog_was" ] && what=$(game_error) && [ -n "$what" ]; then
    echo "Celeste ended with an error (home/Celeste/errorLog.txt has all of it):" >&2
    echo "$what" >&2
    status=1
fi
exit $status
