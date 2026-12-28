# Tomb Raider (OpenLara)

Tomb Raider (1996) through XProger's OpenLara: its SDL2 platform with desktop OpenGL and its
fixed-function path (`FFP`: matrices, client arrays, GL lighting), which is what a GL ES 1.1 class GPU
draws; its shaders need more.

## Upstream

- OpenLara, <https://github.com/XProger/OpenLara>, commit `3b268ca4bf986c380f44a26ffd9218bf6d376249`
- Licence: BSD 2-Clause. The OpenLara patches use the upstream licence.

## Building

```sh
./build.sh work openlara             # from the repository's top: the runtime, Pinedra Collection, this port
bash ports/openlara/build.sh work    # this port alone, once work/runtime/ is there
```

`build.sh WORKDIR` clones OpenLara into `WORKDIR`, applies the port's source patch series in order,
and compiles the SDL2 platform
(`src/platform/sdl2/main.cpp` with stb_vorbis, minimp3 and tinf) in one step in the `pinedra-arm`
container (the runtime dev bundle's `toolchain/Dockerfile`). Out: `WORKDIR/openlara-mister/` with
`OpenLara`, `run.sh` and `VERSION`, for `/media/fat/pinedra/openlara/`.

- `-D__SDL2__ -D_SDL2_OPENGL -DFFP`, `-O2 -std=c++11 -fno-exceptions -fno-rtti`, unused sections dropped.
- SDL2 and `libGL.so.1` from the runtime; sound and the gamepad through SDL.

The series starts with `openlara-pinedra.patch` and includes the fixed-function and follow-up
changes described below.

## What the patch changes

The fixed-function path is what OpenLara's software and PSP renderers share; the patch holds what it
lacked or did wrong on a GL 1.x driver. Its comments say what and why.

- **Render targets**: the shader-driven ambient, water and shadow caches stay disabled in the
  fixed-function path. The follow-up patch checks for working 2D framebuffer targets and uses them
  for reflections and the inventory and statistics backdrops.
- **Textures**: the texture pages filtered (the path made them nearest), mipmap filters only with
  `glGenerateMipmap`, and one white page more for the faces that take a palette colour and no texture.
- **Lighting**: the lights moved into eye space as the meshes are; an untextured face's palette colour
  times the light; the inventory and the GUI drawn without GL lighting, as the shaders' GUI pass is.
- **The MP3 decoder** decodes into a buffer of its own: it wrote up to 4608 bytes past the caller's
  buffer and corrupted the heap.
- **Gamepads** are kept by SDL's instance ID. Player one's Start toggles the inventory, and
  player two's Start joins or leaves split-screen. SDL trigger axes reach the engine's LT/RT inputs.
- **`-s WxH`** for the window's size, and **an FPS counter** at the top right (`PND_SHOW_FPS=1`).

## Fixed-function follow-up

The follow-up patch fixes texture-page sampling and inventory transforms, connects fixed-function
fog and underwater tint, and restores muzzle lighting on room geometry and world sprites. It
also restores baked shading on TR1 PC props and pickups and raises the gain on selected quiet
movement and creature sounds. Save crystals and the Midas sequence use six small 2D room views.
The reflection draw submits ordinary 2D texture coordinates to use Pinedra's fast vertex path.

The optional `OPENLARA_CRYSTAL_REFLECTION=cube4` mode uses a lower-detail save crystal reflection.
The original reflection mode is the default. Very small projected crystals use a simpler draw.

Direct player-two input is opt-in. Set `PND_OPENLARA_P2_NAME` to the device name to try the tested
8BitDo M30 in Microsoft HID mode. On Linux, input-device notifications trigger discovery for this
opt-in path. Player one uses the normal SDL bridge. Use a fresh build directory when switching
between different versions of the follow-up patch.

## TR1 campaign follow-up

- Restores hanging sword rotation and limits Damocles hit checks to the blade's drop path.
- Corrects room and prop shading, muzzle flashes on doors and textured models, and filtering seams on
  matching TR1 PC model materials. Geometry that would exceed the draw-range limit uses the
  original material mapping. Restores selected bat, room-flip and trap audio cues.
- Improves navigation for several TR1 enemies at walls and doors, Pierre's retreat, and crocodile
  floor clearance. Covers wet and dry transitions for rats.
- Adds waterline distortion across wet and dry room boundaries and projects animated caustics onto
  submerged geometry and models. Set `OPENLARA_WATERLINE_BEND=0` to disable the geometry bend.
- Distance-based crystal simplification and opaque room range culling reduce submission overhead.
  The launcher enables opaque range trimming and portal coverage culling by default. Set
  `OPENLARA_AUDIT_CULL_ROOM_RANGES=0` or `OPENLARA_AUDIT_UNION_COVERED_OPAQUE=0` to disable either.
  Drivers with indexed-triangle scissor rejection also honor `PND_SOA_SCISSOR=cull` (default) or `0` (off).
- TR1 PC room surfaces use the authored light levels on fixed-function hardware with texture combiners.
  Set `OPENLARA_TR1_ROOM_GAIN=0` to use the previous room shading.

Shadow dithering is optional. Put `enabled=1` in
`/media/fat/pinedra/settings/openlara-shadow-dither.cfg` and relaunch Tomb Raider. Set `enabled=0` to turn
it off. An explicit `OPENLARA_SHADOW_DITHER` value in the launch environment takes precedence. Dithering
runs before the HUD and leaves average scene brightness unchanged in the measured fixed view.

## On the MiSTer

The game's data folder is `/media/fat/games/pinedra/openlara/` unless it is on a USB drive or the
network share, or the player moved it in Pinedra Collection (`settings.sh` finds it). The names are in
capitals, as OpenLara opens them:

```
DATA/      the CD's DATA folder: LEVEL1.PHD and the other levels, the cut scenes, TITLE.PHD, the .PCX pictures
FMV/       the CD's films (.RPL)
audio/1/   the music: the PC CD's tracks 002.mp3 to 010.mp3 (or .ogg), or a full pack as track_02.ogg and up
home/      .openlara/: the game's settings and saves
```

Pinedra Collection's Install game files takes GOG's setup file as it is: it unpacks the CD image
(`GAME.GOG` with its cue sheet `GAME.DAT`) and the music, reads `DATA` and `FMV` out of the image and
names the tracks `audio/1/0NN.mp3`. `GAME.GOG` with `GAME.DAT`, or the CD's `DATA` and `FMV` folders,
do as well.

Place a copy of the USA PlayStation disc (SLUS-00152) in Collection's install folder or at the top
of a USB drive, beside the GOG setup file. Use one CHD or one CUE with all of its BIN files. Collection checks the
disc's boot ID before offering the import. The original install/openlara-ps1/ location also works.
CHD import uses ARM chdman from Collection's config directory or the MiSTer Disc Tools
installation. Collection installs the movies, loading art and selected audio cues alongside the
PC levels. After success it removes the image from the install folder (not from a USB drive) and scratch files. Keep your original
disc image elsewhere. When the PC campaign is already installed, Launch asks whether to
import the staged media or play now.

Optional PlayStation media from your own disc goes in the Collection install folder or at the top of a USB drive, under
`openlara-ps1/`: `FMV/*.FMV`, `DELDATA/*.RAW`, and `audio/1/track_NN.wav`. Keep each movie's
raw 2352-byte sectors interleaved so the embedded XA audio plays. Number the WAVs using OpenLara's
cue IDs. The prepared WAV import accepts cues through 56 so it leaves the PC ambience available.
Supply only the cues you want to add. The PlayStation media joins the existing PC campaign and
save profile.

For the PC campaign, OpenLara uses PC CD track 4 for the Cistern and track 5 for the wind.
Explicit OpenLara audio overrides in `track_NN` files still take precedence. Texture seam guards
run in the engine when it loads matching PC level textures.

`run.sh` starts `OpenLara -d <data folder> -s WxH` with `HOME` the data folder's `home/`. Music an
older Pinedra Collection installed as `track_02.mp3` to `track_10.mp3` (OpenLara reads those as the
PlayStation's track numbers) is renamed to `002.mp3` to `010.mp3` once, unless a full pack lies beside it.

- **Resolution**: any size, 640 x 480 without a setting; OpenLara draws 16:9 as such.
- **Show FPS**: on by default (`PND_SHOW_FPS`).
- **Mipmaps**: Off uses the original OpenLara texture path. Fast, the Collection default, uses
  bilinear filtering within the nearest mip level. Smooth uses trilinear filtering across adjacent
  mip levels. OpenLara uploads these mip chains for opaque room texture pages. The launcher disables
  the driver-wide mipmap override.
- Vertical sync, multisampling, the frame rate and the processor clock reach the driver through
  `settings.sh`. Use the title's `msaa=0` setting to turn multisampling off.

## The gamepad

The engine's own layout, plus Start and the stick presses. `run.sh` has the runtime's SDL press the
keys 5 and 9 for the stick presses (`PND_PAD_KEYS=l3=5,r3=9`): the engine's save on the spot and its
load, one such save per level.

| Button | In the game | In the inventory |
|---|---|---|
| D-pad, left stick | move | turn the ring, choose |
| A | action: grab, pull, use, shoot | select, use |
| X | jump | back |
| B | roll | back |
| Y | draw and holster the guns | |
| L | look (with the d-pad or the stick) | |
| R, held | walk: no falling off ledges; with left or right a side step | |
| Select, Start | open the inventory, skip a film | close it |
| Right stick | turn the camera round Lara | |
| L3, R3 | save on the spot, load it | |

## Known limitations

- The Caves ridge and Lara head texture guards require matching TR1 PC asset metadata. They cover
  the affected opaque ridge materials and matching faces on the standard gameplay Lara head mesh.
  Fine lines can still show on other materials, including with mipmaps off.
- The Caves ridge fixture checked bilinear and trilinear filtering with no MSAA and with 2× MSAA
  at five camera angles. Those checks cover the guarded ridge materials.
