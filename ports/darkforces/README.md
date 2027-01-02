# Star Wars: Dark Forces

The original PC game runs through Andrea Bogazzi's
[MiSTer branch of The Force Engine](https://github.com/asturur/TheForceEngine/tree/pinedra-mister).
The default renderer uses Pinedra for 3D geometry and texture sampling. Classic
Fixed and Classic Float are also available. F10 cycles the three during play.

## Installation

Copy your installed PC game's four archives and the complete LFD directory into
Collection's install folder or to the top of a USB drive. Select **Dark Forces** and install. The installer
recognises mixed-case filenames and nested folders. It checks for DARK.GOB,
SOUNDS.GOB, SPRITES.GOB, TEXTURES.GOB, LFD/AGENTMNU.LFD and LFD/MENU.LFD.
Keep the other LFD files with them for briefings, menus and films.

The default location is `/media/fat/games/pinedra/darkforces/`. The `user/`
directory there holds settings, pilot records and saves. Collection reads the
loading picture and MIDI previews from the player's GOB files. Previews play
individual cues. The game uses its own interactive iMUSE score.

## Controls and display

Press Start to skip the intro or pause, Select to open options and L3 for the PDA.
In menus use the right stick to point and R3 to click. In options L1 selects
the sidebar, R1 enters the panel, X and Y move up and down, A selects and B returns.

Collection and the Graphics panel share seven resolutions, from 640 × 360 to
1280 × 720, including 640 × 480 for CRT. Use Graphics for VSync, integer HUD
scale, crosshair, MSAA, bilinear filtering, mipmaps and bloom. Bloom can cost
frames at higher resolutions. Lighting, sky and transparency can differ between
the GPU and software renderers.

Enable the crosshair under **Graphics → Crosshair** and set **Thickness** to
**Thin** for finer lines at the same size. **Normal** keeps the original pattern.
Crosshair size is independent of HUD scale.

With Pinedra 3D selected, **Weapon filtering** and **HUD filtering** each offer
**Nearest** (the default) or **Bilinear**. HUD filtering smooths the status
panels and their digits. Messages stay sharp and the HUD keeps its integer scale.

With Pinedra 3D selected, open **Graphics → Lasers**. **Normal** (the default)
uses the original red and green blaster bolts. **Cool** gives them a white core,
a coloured glow and a tapered tail. It works with bloom and dynamic lighting
on or off. The game saves the selection on normal exit.

The Graphics panel also offers dynamic lighting, sprite and weapon lighting,
smooth distance lighting, texture-aware lighting and shadows. These options
default to off. When dynamic lighting is enabled, shooting out a lamp stops
it lighting nearby surfaces, including after loading a save.

## Build

Run `bash build.sh WORKDIR darkforces` from the Collection root with Git, curl
and Docker. The recipe uses git clone, exports the pinned commit and compiles
offline inside pinedra-arm using the same verified Zig toolchain as MDK.
The shared runtime supplies SDL2, SDL2_image and OpenGL.
