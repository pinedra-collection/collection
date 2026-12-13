# Hexen, Deathkings and Heretic (dsda-doom)

Raven's two games on the Doom engine, Hexen with its expansion Deathkings of the Dark Citadel and
Heretic, through dsda-doom, PrBoom+'s successor (the same line of code as the Doom port and the same
fixed-function OpenGL renderer).

## Upstream

- dsda-doom 0.25.6, <https://github.com/kraflab/dsda-doom>, tag `v0.25.6`. It is the last version
  whose renderer draws without shaders: from 0.26 on the engine refuses to start without shader objects.
- Licence: GPL 2 or later. `dsda-doom-pinedra.patch` and `oplmus.c` are under the same licence.

## Building

```sh
./build.sh work hexen              # from the repository's top: the runtime, Pinedra Collection, this port
bash ports/hexen/build.sh work     # this port alone, once work/runtime/ is there
```

`build.sh WORKDIR` clones dsda-doom into `WORKDIR`, applies the patch and builds as the Doom port does,
in the `pinedra-arm` container (the runtime dev bundle's `toolchain/Dockerfile`). Out:
`WORKDIR/hexen-mister/` with `dsda-doom`, `dsda-doom.wad`, `oplmus`, `run.sh`, `heretic.sh`,
`deathkings.sh`, `VERSION` and `LICENSE-dsda-doom.txt`, for `/media/fat/pinedra/hexen/`.

- SDL2, SDL2_image, SDL2_mixer and GLU from the runtime; without zlib, libmad, FluidSynth, DUMB,
  vorbisfile and PortMidi. The music is the engine's own OPL2 synthesizer with the game's `GENMIDI`
  instruments: the sound of a DOS machine's AdLib or Sound Blaster.
- `oplmus` (`oplmus.c`, `oplmus WAD OFFSET LENGTH [GAIN]`) is that OPL player as a program of its own:
  it renders a music lump as 48 kHz 16-bit stereo on its standard output, for Pinedra Collection's
  music player.

## What the patch changes

- **A call through a missing function.** Without shaders, the fuzz effect's end took two null pointers
  for "the shader is on" and called `glUseProgramObject`: every level crashed at its first frame.
- **The scene straight to the window.** 0.25.6 draws every frame into a texture and copies it to the
  window; as in PrBoom+, it does so now only while an effect needs it (invulnerability).
- **Hexen's title song** is taken by its own name when SNDINFO names none for it (the title was silent).
- **No wipe screens captured in Hexen**, which never runs the wipe: the engine copied the screen into
  two textures for it at each change of scene and never freed them, until texture memory ran out.
- **The engine's questions** (quit, end the game, overwrite a save, Nightmare) take Enter as yes and
  Backspace as no, as in the Doom port.
- **The engine's clock after 35 minutes** (upstream's fix 71b59e3bf, from 0.27.0). On the MiSTer's 32-bit
  ARM the elapsed time's seconds times a million ran over a 32-bit number 35.8 minutes after the start.
  From then on the mouse's stutter correction swallowed nearly all mouse motion, so the right stick,
  which turns as the mouse does, stopped turning until the game was started again.

## On the MiSTer

The data folder `/media/fat/games/pinedra/hexen/` (unless it is on a USB drive or the network share, or
the player moved it in Pinedra Collection) is shared by the three games:

```
hexen.wad                         Hexen 1.1, the DOS version's file
deathkings/hexdd.wad              Deathkings (needs hexen.wad)
heretic/heretic.wad               Heretic: Shadow of the Serpent Riders
heretic/shareware/heretic1.wad    or Heretic's shareware episode, which Get the demo downloads
addons/                           map packs and mods for the Selected Add-on row
home/                             dsda-doom.cfg and the saved games
```

`run.sh` runs the engine in the data folder as the Doom port does (`HOME` its `home/`, `DOOMWADDIR` the
package folder). `deathkings.sh` loads `hexdd.wad` over `hexen.wad` (`PND_PWAD`); `heretic.sh` takes the
first of its WADs found (`PND_IWADS`) and passes `-heretic`, since the engine knows the game only by the
name `heretic.wad`. Saved games go to `home/save-GAME/`, an add-on's to `home/save-GAME-addons/NAME/`.

- **The first configuration** binds the next and previous weapon to `]` and `[`, sets the OPL gain
  (`mus_opl_gain`) to 200, four times the engine's (at its own gain the music lies about 20 dB under
  the effects), and the brightness (`usegamma`) to level 2 of 0 to 4. F11 steps through the levels. A
  configuration from before that default gets level 2 once, in place of its 0 (`home/.usegamma2`
  marks it).
- **Every start** (`-assign`): the left stick as the engine's game controller, the menu's video mode
  OpenGL and Pinedra Collection's size, and Show FPS as the engine's counter. The gamepad's buttons in
  the engine's bindings are cleared (the buttons come as keys), and the arrows are added to forward,
  back and the turns.
- **Resolution** (640 x 480 without a setting), **vertical sync** on by default, **Show FPS**, and the
  **Selected Add-on** row: Hexen-format maps for Hexen and Deathkings, Doom-format `ExMy` maps for
  Heretic, WADs without maps for all three; no add-on over Heretic's shareware episode.

## The gamepad

The runtime's SDL presses keys and moves the mouse for the buttons and the right stick
(`PND_PAD_KEYS`, `PND_PAD_MOUSE`); the engine reads the left stick itself, by its tilt.
`PND_HEXEN_STICK=keys` makes the left stick press keys instead.

| Button | Does |
|---|---|
| Left stick | forward, back, strafe, with the stick's tilt |
| Right stick | turn (`PND_DOOM_TURN` degrees a second at full tilt, 240); look up and down with free look on |
| D-pad | forward, back, turn (the arrows); the menus |
| A | use; Enter in a menu |
| B | jump (Hexen); back in a menu |
| X, Y | inventory left, right |
| L | use the artifact |
| R, R2 | fire |
| L2, L3 | next, previous weapon |
| R3 | fly up |
| Select | the map |
| Start | the menu |

## Known limitations

- The engine does not play Hexen's four-level demo version.
- A key bound anew in the engine's menu does not take its gamepad button along.
- No UDMF maps, and for these games no DeHackEd patch alone as an add-on.
