# Quake III Arena and Team Arena (ioquake3)

Quake III Arena and its expansion Team Arena through ioquake3's GL1 renderer. The GL functions come
from the Pinedra driver through the runtime's SDL2; sound goes through the runtime's OpenAL Soft, which
mixes in SDL's audio thread rather than the game's.

## Upstream

- ioquake3, <https://github.com/ioquake/ioq3>, commit `3ef30e75` (the commit Debian's 1.36+u20251228
  package is built from)
- Licence: GPL 2. The patches in this folder are under the same licence.

## Building

```sh
./build.sh work quake3             # from the repository's top: the runtime, Pinedra Collection, this port
bash ports/quake3/build.sh work    # this port alone, once work/runtime/ is there
```

`build.sh WORKDIR` clones ioquake3 into `WORKDIR`, applies the patches and builds with CMake in the
`pinedra-arm` container (the runtime dev bundle's `toolchain/Dockerfile`). Out: `WORKDIR/q3-mister/`
with `ioquake3`, `run.sh`, `teamarena.sh`, `q3config.cfg`, `alsoft.conf`, `native/` (the game libraries
`cgame.so`, `qagame.so`, `ui.so`) and `native/missionpack/` (Team Arena's), for `/media/fat/pinedra/q3/`.

- The client alone, the GL1 renderer linked in: no server, no GL2 renderer, no Vorbis or Opus codecs,
  no VoIP.
- Native game libraries instead of QVMs: the 1.32 game code the demo's QVMs hold too, faster than the
  QVMs through the engine's ARMv7 compiler (a pure server falls back to the QVMs).
- OpenAL opened at run time (`USE_OPENAL_DLOPEN`); HTTP downloads through the MiSTer's own
  `/usr/lib/libcurl.so.4`, opened at run time (`USE_HTTP`).
- `-fno-math-errno`: rounding by the VFP instead of calls into libm.

## What the patches change

| Patch | Change |
|---|---|
| `r_ftol_vfp.patch` | The renderer's `ri.ftol` (`lrintf` through a pointer, a libm call on ARMv7) as one VFP conversion, with the same result |
| `r_dlight_neon.patch` | The dynamic lights' vertex loop (`ProjectDlightTexture`) four vertices at a time in NEON, with the scalar loop's results |
| `r_portal_scissor.patch` | A portal's or mirror's view is drawn only where its surface is on the screen (its scissor), not over the whole screen before the main view covers it |
| `ui_no_cdkey.patch` | No CD key screen before the main menu, and every menu's key check passes (a server's own menu pack or a pure server's QVMs asked for one; the key only ever went to id's long-gone authorization server). Setup's CD Key entry still takes a key |
| `ta_pak0.patch` | Team Arena starts with its `pak0.pk3` alone (Steam's copy lacks the point release's `pak1.pk3` to `pak3.pk3`, whose game code the native libraries hold) |
| `http_cainfo.patch` | HTTPS downloads use the certificate authorities `CURL_CA_BUNDLE` names: the MiSTer's libcurl has none of its own |
| `http_fallback.patch` | A download site that does not answer within 6 s, or sends less than a byte a second for 20 s, fails, and the client reconnects and downloads through the server itself; the error message shows the URL |
| `pad_menu.patch` | A game controller in the menus: the d-pad and the left stick as the arrows, A as Enter, B and Start as Escape |

## On the MiSTer

The game's data folder is `/media/fat/games/pinedra/q3/` unless it is on a USB drive or the network
share, or the player moved it in Pinedra Collection (`settings.sh` finds it):

```
baseq3/        the full game's .pk3 files
demoq3/        or the demo: pak0.pk3 and vm/ (Pinedra Collection's Get the demo downloads it)
missionpack/   Team Arena's pak0.pk3 (beside the full game's baseq3/)
home/          the configuration, the CD key and downloads, written by the game
```

`run.sh` passes `fs_basepath` (the package folder: the native libraries, copied into its game folder,
come before a pk3's QVMs), `fs_steampath` (the data folder's pk3s) and `fs_homepath` (the data folder's
`home/`). With the demo it adds `com_basegame demoq3` and `sv_pure 0`, since ioquake3 refuses the 1999
QVMs inside the demo's `pak0.pk3`. `teamarena.sh` sets `PND_Q3_GAME=missionpack`: `fs_game missionpack`,
`sv_pure 0`, its own libraries and configuration, its own entry in Pinedra Collection.
`PND_Q3_GAME=demoq3` plays the demo beside the full game.

At the first start `q3config.cfg` (the gamepad, the FPS counter, automatic downloads) is copied to
`home/<game>/`; the game rewrites it from then on. `run.sh` also limits OpenAL to 48 sound sources
(ioquake3's default is 96; the mixing shares a core with the driver's thread) and points `ALSOFT_CONF`
at `alsoft.conf` (22,050 Hz, the game's own rate, a linear resampler, no limiter). From Pinedra
Collection's settings:

- **Resolution**: `+set r_mode -1` with the custom size while `q3config.cfg` holds no `r_mode`.
- **Show FPS**: `cg_drawFPS`. **Auto download** (on by default): `cl_allowDownload`. Both at every start.
- **Frame rate** of 75 and up: `com_maxfps 125`, so the engine's own cap of 85 does not hold the game
  under the screen's rate; the earlier value is noted beside the configuration and restored later.
- **Textures**: `r_texturebits 16` unless the game's own menu chose 16 or 32 bits (lightmaps stay 32-bit).
- `CURL_CA_BUNDLE` is update_all's certificate list (`/media/fat/Scripts/.config/downloader/cacert.pem`),
  else the one Pinedra ships (`/media/fat/pinedra/cacert.pem`), unless already set.

## The gamepad

| Button | Does |
|---|---|
| Left stick | move |
| Right stick | look (about 165 degrees a second at full tilt) |
| D-pad | forward, back, turn |
| A | jump |
| B | crouch |
| X, Y | previous, next weapon |
| R, R2 | fire |
| L, L2 | walk |
| Select | scores |
| Start | menu |

## Known limitations

- A configuration from an earlier version keeps its own bindings; delete it to get the port's.
- A mod's game code runs as QVMs through the engine's ARMv7 compiler: there is no native library for a mod.
