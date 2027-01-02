# Rogue Squadron 3D

The campaign includes 16 story missions and three unlockable bonus missions.
The briefing and hangar are simplified. Multiple pilot profiles, movies and music are unavailable.
Some lighting, transparency and sound effects are approximate.

## Install and fly

Collection includes the MiSTer executable and launcher. Copy the GOG offline installer
`setup_sw_rogue_squadron3d_2.0.0.3.exe` into `pinedra/install/`, or copy both `DATA.DAT`
and `DATA.HDR` from `ROGUE/DATA/OUT` there. Select **Rogue Squadron 3D → Install game files**.
The game reads these archives from `games/pinedra/rogue3d/` by default.
Keep `campaign.sav`, `mister-controls.cfg` and `mister-video.cfg` there when updating.

Choose **Start** to resume at the next mission. Use Left and Right on the mission and craft
screens to cycle unlocked choices. Press Enter or A to select, then again to launch.
Each story victory unlocks the next mission. Earn at least bronze, silver or gold across
all 16 story missions to open the corresponding bonus mission. Replay eligible missions
to fly the Naboo Starfighter. For example, after winning at Mos Eisley, select mission 1
and press Right on the X-wing screen.

**Graphics → Bloom** controls engine glow. Choose Off, Normal (default) or Strong.
The glow brightens under acceleration.

**Graphics → Lasers** changes player and enemy fire independently of engine bloom.
Cool (default) gives bolts a bright core and a red, green or blue edge at every
detail level. Normal uses the original game models.

**Graphics → Reticle** switches between Normal (original artwork) and Sharp
(default). Sharp smooths the green gunsight, yellow homing and bomb sights,
and red target lock markers. You can switch during flight.

Press **Esc, Tab or Start** during flight to open the pause menu. Choose **Controls** to
change bindings or **Graphics** to adjust the picture. Esc or B backs out of either page
and keeps the flight paused. Choose **Resume** or press Esc, Tab or Start again to fly.
**Return to Title** requires confirmation with Enter or A. Esc cancels the prompt.
At the title screen, Esc exits to the Collection.

Wins automatically save completed missions, best medals and upgrades to a single
`campaign.sav` beside the game data. Each launch starts with three lives.
Press Enter or A on the results screen to continue to mission selection, or Esc or B
to return to the title. A failed mission leaves your previous save intact.

You can also open **Options → Controls** from the title screen.
Select an action with Up or Down, press Enter or A, then press a key or gamepad button.
Reusing a binding swaps the two actions. Esc or Start cancels capture.
**Restore Defaults** asks for confirmation. Changes save automatically to `mister-controls.cfg` beside the game data.

Use letters, digits, Space, Shift or Ctrl, or the pad's A, B, X, Y, L1, R1, L3 or Select.
Steering, mouse controls, R2 fire and menu shortcuts stay fixed. Camera and cockpit start with keyboard bindings only.

By default, use the left stick,
D-pad, arrow keys or WASD to fly. Fire with A, the right trigger or Space. Use B or X for
secondary fire, the shoulders or left Ctrl and left Shift for brake and thrust,
and R3 or F2 for graphics. C cycles cameras and 0 toggles the cockpit.

Move the mouse to steer and pitch. Stop moving to return to neutral. Hold left click for
lasers. Right-click to fire the secondary weapon, which depends on the craft and mission.

Under **Pause → Flight Settings** or **Options → Settings**, toggle **Invert Mouse Y**, **Invert Gamepad Y**
or **Invert Keyboard Y** independently. The gamepad switch covers the left stick and D-pad.
These settings affect pitch only during flight. They default to Off and save automatically.
Use **Mouse Flight** on the same page to disable mouse steering or choose Low, Normal or High sensitivity.

The first launch defaults to 640×480. In Graphics, Resolution cycles through every size.
Aspect ratio jumps to the nearest height in 4:3, 16:9 or 16:10. The 4:3 sizes are
640×480, 720×540, 800×600, 960×720, 1024×768, 1280×960 and 1440×1080.
The cockpit view widens while menus stay at 4:3.
F3 cycles profiling and F4 changes fog. F6 and F7 at the title run 600 frames of straight
flight or turning and firing, respectively, and exit.

Scoundrel's MusyX mixer plays positional effects, timed laser bursts and radio speech
directly at 48 kHz in stereo. The audio thread uses CPU 1 by default.
Set `PND_AUDIO_CORE=0` to move it to CPU 0.

## Sources

The build uses [Scoundrel](https://github.com/joankaradimov/scoundrel/tree/9ccb66c6fd02b7fc3206066d768c87c89298b6e4),
which reconstructs code and data from the PC executable. Its README asks that the source
stay private and lists no redistribution licence.

To rebuild from the Collection root, run `PND_NO_COLLECTION=1 ./build.sh work rogue3d`
with Docker and GitHub CLI. Set `SCOUNDREL_DIR` to use an existing checkout of the pinned
revision. The executable and launcher go into `work/rogue3d-mister/`.

In the patched build tree, `make -f pinedra/Makefile build/sound-test` builds an optional
ARM test. Run it from the directory containing the GOG archives to check all 147 effects,
546 speech clips, stereo positioning and the timing of linked and quad fire.

The Pinedra adapter uses the GPLv3 menu and graphics code from the earlier GOG preview
and [Pinedra's HUD font](https://github.com/catallo/pinedra-gpu/blob/10e9016c9f4733a7824020805cfa285644b13b1f/driver/src/hud_font.h).
See `pinedra/LICENSE_MENU` and `pinedra/LICENSE_DEJAVU`. The archive reader follows the
[ReRogue format notes](https://github.com/dpethes/rerogue/blob/master/doc/file_data_spec.txt)
and [RS64 Explorer](https://github.com/MikeSemicolonD/RogueSquadron64Recomp/tree/main/tools/web/rs64-explorer).
