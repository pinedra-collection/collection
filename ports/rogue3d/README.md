# Rogue Squadron 3D

This preview runs **Ambush at Mos Eisley** in the X-wing. You need a local build and your GOG files.
It includes combat, speech and sound effects. The briefing and hangar are simplified. Campaign progression,
pilot saves, movies and music are unavailable. Some lighting, transparency and sound effects are approximate.

## Build for local use

Scoundrel reconstructs code and data from the PC executable. Its [README](https://github.com/joankaradimov/scoundrel/tree/0b0dfa3669037df38005cf9f070e62be37348c13)
asks that it stay private. No redistribution licence is listed. Keep the built program private.
Only the launcher, instructions and notices go in the Collection package.

Use the Collection build environment with Docker and authenticated GitHub CLI, or set
`SCOUNDREL_DIR` to an existing checkout containing the pinned commit. From the Collection root run

```sh
PND_NO_COLLECTION=1 ./build.sh work rogue3d
```

On an SD card with Collection and this launcher entry installed, put the contents of
`work/rogue3d-mister/` in `pinedra/rogue3d/`. Copy `work/rogue3d-local/rogue3d` beside `run.sh`.
Use a fresh work directory if you have built an earlier preview.

## Install and fly

Use the GOG offline installer `setup_sw_rogue_squadron3d_2.0.0.3.exe` in Collection's install
folder, or supply `DATA.DAT` and `DATA.HDR` from `ROGUE/DATA/OUT` together. The game reads these
archives from `games/pinedra/rogue3d/` by default. No N64 ROM or Windows game executable is needed.

Press Enter or A three times to select Start, the mission and the X-wing. Use the left stick,
D-pad, arrow keys or WASD to fly. Fire with A, the right trigger or Space. Use B or X for
secondary fire, the shoulders or left Ctrl and left Shift for brake and thrust, Start or Tab
to pause, and R3 or F2 for graphics. Esc leaves flight.

The first launch defaults to 640×480. Select aspect ratio before resolution in Graphics. 4:3,
16:9 and 16:10 are available. The cockpit view widens while menus stay at 4:3.
F3 cycles profiling and F4 changes fog. F6 and F7 at the title run 600 frames of straight
flight or turning and firing, respectively, and exit. The mixer outputs 48 kHz stereo on
CPU 1 by default. Set `PND_AUDIO_CORE=0` to move it to CPU 0.

## Sources

The Pinedra adapter uses the GPLv3 menu and graphics code from the earlier GOG preview
and [Pinedra's HUD font](https://github.com/catallo/pinedra-gpu/blob/10e9016c9f4733a7824020805cfa285644b13b1f/driver/src/hud_font.h).
See `pinedra/LICENSE_MENU` and `pinedra/LICENSE_DEJAVU`. The archive reader follows the
[ReRogue format notes](https://github.com/dpethes/rerogue/blob/master/doc/file_data_spec.txt)
and [RS64 Explorer](https://github.com/MikeSemicolonD/RogueSquadron64Recomp/tree/main/tools/web/rs64-explorer).
