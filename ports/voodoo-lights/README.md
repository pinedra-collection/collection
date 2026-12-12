# Voodoo Lights

Voodoo Lights, Sérgio Duarte's 3dfx screensaver of 1997, his entry for the "Operation 3DFX" screensaver
contest: sparks, flares, embers and streaks of light drifting past the camera, drawn additively, 25
frames a second as on the Voodoo. Built from his Glide sources with a small Glide of our own on SDL2
and OpenGL 1.x.

## Upstream

- Voodoo Lights, its sources as Sérgio Duarte released them (Microsoft Visual C++ 4.0, Glide 2.x), from
  the CD "The Best of Down Under Games" (1997), folder `3dfx Screen Savers/VoodooLights/`, as
  discmaster.textfiles.com serves it: <https://discmaster.textfiles.com/file/11081/The%20Best%20of%20Down%20Under%20Games.iso/3dfx%20Screen%20Savers/VoodooLights/Sources/main.c>
  and the folder's other files. Each file's SHA-256 is pinned in `sources.sha256`.
  Licence: as stated there.

## Building

```sh
./build.sh work voodoo-lights             # from the repository's top: the runtime, Pinedra Collection, this port
bash ports/voodoo-lights/build.sh work    # this port alone, once work/runtime/ is there
```

`build.sh WORKDIR` downloads the 40 files of the original's `Sources/` that the build takes into
`WORKDIR/voodoo-lights-orig/` and checks each one's SHA-256, copies them into `WORKDIR/voodoo-lights-src/`
with Unix line ends (the bytes otherwise as they are: ISO-8859-1, the original's Portuguese comments,
which the patch's context holds too), applies the patch and builds in the `pinedra-arm` container (the
runtime dev bundle's `toolchain/Dockerfile`), linking the runtime's SDL2 and GL. Out:
`WORKDIR/voodoo-lights-mister/` with `voodoo-lights`, `run.sh` and `VERSION`, for
`/media/fat/pinedra/voodoo-lights/`. The package holds the program alone, no texture.

Not taken from `Sources/`: `win.c` (Win32's window and loop; the folder's `win.c` replaces it), `input.c`
and `input.h` (not in the original's build, and they do not compile), the Visual C++ project files and
`Readme.txt`.

The folder's own files:

| File | What |
|---|---|
| `glide.h` | A stand-in for Glide 2.x's header: the types, constants and calls Voodoo Lights uses, so that its sources keep their Glide calls |
| `glide_common.c` | Those calls: the render state, Glide's screen-space vertices (the snap bias taken off, s/w and t/w back to 0 to 1), `grDrawPolygon` as a triangle fan, `grAADrawLine` as a quad 1.5 pixels wide, and the `.3df` textures (their text header, the levels largest first, 16-bit texels big-endian), converted to RGBA8888 with every mip level down to 1 x 1 |
| `glide_gl.c` | The backend on SDL2 and OpenGL 1.x: the window (`-s WxH`), the original's 800 x 600 screen scaled into it at 4:3 with black bars (`VL_STRETCH=1` fills it), client arrays, the blend factors, the textures (`GL_LINEAR_MIPMAP_NEAREST`, wrap, as the original's bilinear `GR_MIPMAP_NEAREST`), the input |
| `vl_backend.h` | What the shim needs from the backend, and the 40 ms step |
| `win.c` | The program: `main()`, one step every 40 ms, the end at a key or a button after the first 2 s, `-s WxH`, `--seconds N`, `--frames N` |

How the Glide calls map: `grAlphaBlendFunction(ONE, ONE)` is `glBlendFunc(GL_ONE, GL_ONE)` (every
sprite, additive), `guColorCombineFunction(TEXTURE_TIMES_ITRGB)` a texture with `GL_MODULATE`, `ITRGB`
(the star lines) no texture, `grBufferClear` and `grColorMask` their GL namesakes, `grBufferSwap` a swap.
Glide's own logo (`grGlideShamelessPlug`) is not drawn.

## What the patch changes

Each change is marked `Pinedra:` in the code.

- **For gcc and Linux**: no `windows.h` or `conio.h`; the declarations MSVC 4 did without
  (`cell_MainLoop`, `hw_VoodooChipset`, the includes of `tex.h`, `clip.h` and `win.h` where their calls
  are); `Gravity` no longer `static` (its header declares it `extern`); `getenv` for the original's
  `VoodooLights_Texture_Path`, `textures/` beside the program without it (`./Textures` was the
  original's).
- **A step of 40 ms.** The original measured the time between frames, but ran at 25 frames a second
  (a swap every third refresh at 75 Hz), and much of its cells' life is counted in frames, not seconds:
  sparks fade by 0.965 a frame, embers by 0.85, speeds are damped by 0.95, a flare gives a spark with a
  chance of 0.8 a frame. A fixed step of 0.04 s, one every 40 ms (`win.c`), keeps its look. A frame that
  takes longer slows the screensaver down rather than changing it.
- **The original's memory bugs**:
  - the palette's set-up ran to 256 over an array of 4 (`rgb.c`), writing over 4 KB of other data;
  - the cells' main loop started at `cells[2048]`, one past the array, and could call through it
    (`cell.c`);
  - the clipper's vertex list had room for 10, where a quad clipped by six planes takes 10 and the end
    marker (`cell.c`: 16 now);
  - a full pool of 2048 cells gave an uninitialised pointer (`cell.c`: a spare cell that is never drawn;
    the pool never fills in practice, about 820 cells at most);
  - a glow line's first end had no texture coordinates (`cell_tp7.c`: the glow's centre, as its other end);
  - each texture's file buffer (up to 175 KB, nine of them) was never freed, and `tex_InitTexture` lacked a `return` on its
    error path (`tex.c`).

## On the MiSTer

The data folder is `/media/fat/games/pinedra/voodoo-lights/` unless it is on a USB drive or the
network share, or the player moved it in Pinedra Collection (`settings.sh` finds it):

```
textures/   flare1.3df, flare2.3df, flare3.3df, glow.3df and title.3df, the original's textures
```

Pinedra Collection's Get the game downloads the five from discmaster.textfiles.com and checks each one's
SHA-256. `run.sh` sets `VoodooLights_Texture_Path` to the data folder's `textures/` and starts the
program at Pinedra Collection's Resolution (640 x 480 without a setting), the original's 800 x 600 in it
at 4:3. Vertical sync and the frame rate reach the driver through `settings.sh`; the program prints its
frame rate to its log every 10 s.

Its tile in Pinedra Collection's grid is `title.png`, its title screen as the Pinedra GPU draws it (800 x 600,
the 4:3 part around the title of a 1920 x 1080 screenshot). Pinedra Collection downloads it from this
repository once the textures are there (`art.c`'s `art_thumb`): the textures are `.3df` files, which its
pictures do not read.

Any key or button ends it, as a screensaver: not in its first 2 seconds, so that the press that started
it does not end it at once.

## Known limitations

- 25 frames a second, as the original: on a 60 Hz screen its frames show for two and three refreshes in
  turn, a slight unevenness; at Frame rate 50 they are even.
- The lines are quads 1.5 pixels wide (in the original's 800 x 600) without the antialiased fringe the
  Voodoo drew, and the glow lines' first ends take the glow's centre: both guesses, as the sources do not
  say.
- No frame counter on the screen (`PND_SHOW_FPS`): the program prints its rate to its log instead.
