# Tyrian (OpenTyrian)

Eclipse Software's Tyrian (1995, Tyrian 2.1 freeware since 2004) through OpenTyrian, a port of the DOS
game to SDL2 that plays its original files. It draws the game's 320 x 200 picture in software and hands
it to SDL2's renderer as a texture every frame, which SDL2's OpenGL renderer in the runtime draws with
the Pinedra driver.

## Upstream

- OpenTyrian, <https://github.com/opentyrian/opentyrian>, commit `26e40a2`
- Licence: GPL 2. `opentyrian-pinedra.patch` is under the same licence.

## Building

```sh
./build.sh work tyrian             # from the repository's top: the runtime, Pinedra Collection, this port
bash ports/tyrian/build.sh work    # this port alone, once work/runtime/ is there
```

`build.sh WORKDIR` clones OpenTyrian into `WORKDIR`, applies the patch and builds it with its own
Makefile in the `pinedra-arm` container (the runtime dev bundle's `toolchain/Dockerfile`), against the
runtime's SDL2 and without its network play (SDL2_net). It also builds `tyrian-music` (below) from the same
checkout. Out: `WORKDIR/tyrian-mister/` with `opentyrian`, `tyrian-music`, `run.sh` and `VERSION`, for
`/media/fat/pinedra/tyrian/`. The game needs libc, libm and SDL2 alone, `tyrian-music` libc and libm.

## What the patch changes

- **Ship inertia.** The game moves the ship one pixel a frame for the input and adds the input to a
  velocity of up to four pixels a frame, which friction takes away a step every second frame (every
  third up and down): about five frames to full speed, and a drift of some 20 pixels sideways and 30 up
  or down after the input ends. That is the DOS game's own movement, which OpenTyrian keeps. With
  `TYRIAN_INERTIA=0` (Pinedra Collection's Ship inertia: Off) the ship moves at full speed (five pixels
  a frame) from the first frame and stops with the input. The velocity stays for what the game does to
  the ship (collisions' push-back, the magnets, shots), capped together with the input as before, and
  the ship banks by both. The game's demos keep the original movement, which they were recorded with.

## On the MiSTer

The game's data folder is `/media/fat/games/pinedra/tyrian/` unless it is on a USB drive or the network
share, or the player moved it in Pinedra Collection (`settings.sh` finds it). It holds the freeware's
files (`tyrian1.lvl` and the rest), or the folder `tyrian21` itself; Tyrian 2000's files work too.
Pinedra Collection's Get the game downloads the freeware `tyrian21.zip` (4.75 MB, 106 files) from
camanis.net, the host OpenTyrian's own instructions name, checks its SHA-256 and unpacks it there.
Install game files takes a player's own copy from the install folder: the folder that holds
`tyrian1.lvl`. The engine keeps its settings and saved games in `home/.config/opentyrian` in the data
folder.

`run.sh` writes the engine's `opentyrian.cfg` at the first start, and the engine writes it again when it
quits, with whatever the player changed in its menus:

- **The whole screen** at Pinedra Collection's size (`PND_MODE`).
- **Scaler None, scaling Integer:** the 320 x 200 picture goes to the GPU as it is and the GPU enlarges
  it in whole steps, centred. The engine's default Scale2x enlarges in software, which cost the CPU
  5.4 ms of a 28.75 ms frame, plus the upload of a picture four times the size.
- **The gamepad** (below): the engine reads it through SDL's joystick interface itself, and its own
  choice for a pad of this many buttons put the menu on L and pause on R.

Pinedra Collection's settings for the game:

- **Resolution**: 640 x 480 (the default, the picture twice over as 640 x 400), 960 x 720 and 1280 x 720
  (three times over), and 640 x 240: the picture's 200 lines are 400 at 640 x 480, so at 640 x 240
  every game line is one line of the framebuffer and nothing is lost. A 15 kHz CRT shows that as 240p.
  Any other size (a CRT's reduced visible area) runs at 640 x 480, which the driver draws reduced into
  the area.
- **Ship inertia**: Original (the default) or Off (above), as `TYRIAN_INERTIA`.
- **Show FPS**: the driver's counter (`PND_HUD`); the engine has none.
- The game runs at 35 frames a second (the DOS game's 70 Hz, every second refresh), so a Frame rate of
  70 fps scrolls smoothest where the screen takes it.

## The music in Pinedra Collection's Music Player

The game's music is in its `music.mus`: 41 songs (the freeware's) for an AdLib card's OPL FM synthesizer,
in the Loudness Sound System's format. `tyrian-music.c` plays them as the game does: OpenTyrian's Loudness
player (`lds_play.c`) updated 69.5 times a second on its OPL emulator (`opl.c`), at 48 kHz, at twice the
emulator's level as the game mixes it, clipped. Pinedra Collection's Music Player runs it as it runs
Ikaruga's port's player (`ports/config/music.c`):

- `tyrian-music MUSIC.MUS -l`: the songs, a line each with its number, length and fade in ms, and its name
  (the game's own, from `musmast.c`). Each song's length comes from running the player through it without
  sound up to its loop or its end; the player's writes to the emulator, which it never reads back, are
  dropped then (the linker's `--wrap=adlib_write`), and the list takes half a second on the MiSTer.
- `tyrian-music MUSIC.MUS NUMBER MS FADE`: the song as 16-bit stereo at 48 kHz on its standard output. A
  song that loops plays to its loop and fades out over 8 seconds into the repeat; one that ends (the end
  of a level, the game over, the high score table) plays to its end and 2 seconds on.

## The gamepad

| Button | Function |
|---|---|
| A | fire |
| B | change the rear weapon's mode |
| X, L | left sidekick |
| Y, R | right sidekick |
| Start | the game's menu |
| Select | pause |
| D-pad, left stick | move, the menus |
