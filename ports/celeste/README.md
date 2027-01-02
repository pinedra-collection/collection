# Celeste

Maddy Makes Games' platformer of 2018, its own Linux build (C# on FNA) running on Mono 6.12 on the
MiSTer's ARM, drawing with Pinedra GPU's core of the OpenGL ES 2 profile ([`es2core`](../es2core/), a core of its
own: the shared core has no programmable shaders).

## The game's data

Your own copy of **itch.io's Linux download** (DRM-free): its game folder, with `Celeste.exe`, `FNA.dll`
and `Content/`, in the game's data folder (`/media/fat/games/pinedra/celeste` unless Pinedra Collection
moved it). Pinedra Collection's Install game files takes it from the install folder, or those three lying loose there, and checks
`Celeste.exe`'s size (2572800 bytes). Steam's Linux build is not supported: it exits at its start
without the Steam client running.

The install converts the game's sound once (`prepare.sh`, 51 minutes at 800 MHz, which Pinedra Collection runs and shows
the progress of; again when the game's files are installed again): FMOD's banks hold
Vorbis, which FMOD decodes on a thread of its own, a quarter of a core on the MiSTer. `bin/fsbfad`
re-encodes them as FMOD's FADPCM at 24 kHz, the rate the game's sound is mixed at here; the frames of
the heavy rooms get 4 to 5 ms shorter. The banks' events and markers stay as they are.

It also makes the text a size larger: the languages written in Renogare (english, French, German,
Italian, Spanish, Brazilian Portuguese) are set to 69 in place of 64 in their `Content/Dialog/*.txt.export`,
with a face of that size (`Content/Dialog/Fonts/renogare69.fnt`, `renogare69_0.png`) that `bin/celfont`
makes from the game's 192 one: the game lays its text out by the face's own metrics, so a size between
its faces (64 and 192) needs a face of its own. `CEL_FONT=N pinedra/celeste/prepare.sh` another size,
`CEL_FONT=64` the game's own.

Last, the textures as the port shows them (most at half their size) go into one file, `textures.pnd` (59 MB), and
the picture shown while the game starts into `splash.raw`: some minutes. Without them the game starts too, slower.

## Playing

The game's own menus and controls. It takes the gamepad's buttons by their names: A confirms and jumps, B goes back,
Start pauses. Saves and settings are in
`home/Celeste/Saves` of the data folder. Pinedra's graphics presets are in the game's options
(CelestePatches): distortion, bloom, lighting and particles start off, which the measurements below
assume.

- **Size**: Pinedra Collection's Resolution, the whole screen. The game letterboxes its 16:9 picture in
  a 4:3 window, so a 4:3 CRT shows it unstretched. 640 x 480, the default, is drawn at 320 x 240 and
  enlarged by the core (the game's world is 320 x 180 pixels anyway; its menus' text is coarser).
  `CEL_FULL=1` draws 640 x 480 itself, at about 30 % more time in the menus.
- **CRT**: Pinedra Collection's CRT visible area shrinks the picture into the middle of the screen
  (90 %: 288 x 216 in 320 x 240, the ES2 driver's frame, black around it; no cost measured). 320 x 240
  is 240p on a 15 kHz CRT; with `CEL_FULL=1` the 240p setting shows the 640 x 480 picture as 640 x 240.
  HDMI fits the 4:3 framebuffer by its size, so the shape holds there too, unless the core's OSD has
  "Full screen" on.
- **Vertical sync** is on unless changed: without it the driver of this core draws into the picture on the screen,
  which tears. **Show FPS** is the driver's overlay, as the game has no counter.
- On the ES2 core 1.1.0 (`es2-20261229`) and its driver, 320 x 240, Vertical sync on (2026-12-29): the title and the
  prologue's first room at 60 pictures a second, the main menu at 51. On core 1.0.0 the title was at 33.

## The program

It is built and released in its own repository, <https://github.com/gmcnaught/celeste-mister>, because its build needs the
game's own assemblies and FMOD's SDK. That repository has the sources, what the port changes with the measurements, and
the licences. The folder here has the pin (`build.sh`: the release's address and SHA-256), the start script (`run.sh`)
and the install step (`prepare.sh`). Pinedra Collection downloads the program when a player installs the game, so the
MiSTer has to be online then.

The release includes the FMOD Studio 1.10.14 libraries, which are not free software: their licence allows them for
non-commercial use. Audio engine: FMOD Studio by Firelight Technologies Pty Ltd. Nothing of the game's is in the
release or here.
