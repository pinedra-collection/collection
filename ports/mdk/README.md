# MDK

Shiny Entertainment's 1997 game through
[MDK SDL](https://github.com/nautilusbits/mdk-sdl),
originally by Marek Draškaba, with the MiSTer port as patches in this
folder. The ARM CPU runs the game and
Pinedra draws the scene. The Collection launcher uses the shared runtime.

## Install and play

Put your GOG offline installer (`setup_mdk_1.0_hotfix_(56405).exe`) in
Collection's install folder or at the top of a USB drive. You can also use the installed game's `TRAVERSE`,
`FALL3D`, `STREAM` and `MISC` folders. Select MDK and install.
The installer checks all six missions and includes slides and films when
present. The catalogue picture comes from
`MISC/MDKS_001.GIF` and the music player reads a WAV cue from each mission's SNI.

The default data folder is `/media/fat/games/pinedra/mdk/`. Saves and settings
live in its `user/` directory, including when you move the data to another drive.
The port contains no retail data.
The MiSTer build omits the desktop HD texture generator and its HTTP clients.
The game runs offline.

Arrows and Enter navigate the menus. Esc pauses. WASD moves, Space jumps,
Shift runs, Ctrl fires and the right mouse button switches to the sniper scope.
On a mapped controller use the left stick to move, the right stick to aim,
A to select or jump, RT to shoot, LT for sniper and Start to pause.
A and B refer to your MiSTer button assignments. In Options → Gamepad, all
four face buttons can be bound. Start and Esc cancel the binding prompt.
MDK reads MiSTer player 1 through Pinedra SDL2. Press a button on your
preferred controller first. If a control is missing, open the MiSTer OSD
(F12) while MDK runs and choose **Define joystick buttons**. Assign all
twelve buttons, including L2, R2, L3 and R3 after Start. The triggers
are digital and appear as LT and RT in the game.

## Video

Collection defaults to 640 × 480. Options → Video works from the main menu
and while paused. Both menus use the same resolution in `user/settings.cfg`.

| Shape | Render sizes |
|---|---|
| 4:3 | 640 × 480, 720 × 540, 800 × 600, 960 × 720 |
| 16:9 | 640 × 360, 960 × 540, 1280 × 720 |

For 480i use 640 × 480 and 15 kHz analog video with interlaced lines at 60 Hz.
Leave 240p off. For 1080p HDMI the two 540-line modes scale twice vertically.
For the game's 30/60 fps cap leave vertical sync under game control and the
refresh rate at native 60 Hz. Large scenes and higher resolutions can run slower.
HUD scale is 1× or 2×. Bilinear filtering and mipmaps apply to the world
independently, keeping Kurt, the HUD and menus sharp.

MSAA smooths polygon edges. Switch it on or off in Video, including while
paused. It defaults to On unless MDK already has a saved setting. If Video
shows **MSAA: Off (driver)**, check for `msaa=0` in Collection's
`settings/mdk.cfg`. Remove that line and relaunch to enable the switch.

## Build

From the Collection root, with Docker, Git and curl,
run `PND_NO_COLLECTION=1 ./build.sh work mdk`. The output is `work/mdk-mister/`.
The recipe clones the clean `main` branch of
[asturur/mdk-sdl](https://github.com/asturur/mdk-sdl) and exports commit
`367cc6fcddf34de3195a0ece71a010deb06820fd` to a temporary directory.
It applies the eight MiSTer patches in `ports/mdk/` to that export.
The build uses Zig 0.16.0 inside pinedra-arm for C++20 and links
against the SDL2 and GL interfaces pinned by Collection's runtime.lock.

The platform and audio patches adapt SDL3 calls to SDL2. The render patch adds
the Pinedra backend. Game and HUD patches cover scene submission, menus, video
options and the final mission start. Fall, Kurt and stream patches handle their
respective draw paths. The engine and patches use GPLv3. The build carries the
engine licence and the notices for the bundled codecs, JSON and C++ runtime.
