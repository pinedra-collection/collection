# Pilotwings 64

Turbochop's [native MiSTer port](https://github.com/Turbochop/pilotwings64-pinedra) uses the
[US decompilation](https://github.com/n64decomp/pw64/tree/4104217140bf8d51d9d5075f97e527a69367261f).
The ARM build needs the matching US image. Collection verifies the separate release package at build
time and fetches it on installation, following the pinned program convention.

## Installation

1. Put an uncompressed dump of your own US cartridge in `/media/fat/pinedra/install/`.
   The 8 MiB dump may have any filename ending in `.z64`, `.v64` or `.n64`.
2. Select **Pilotwings 64** in Pinedra Collection and install it. An internet connection is needed
   to fetch the program. Collection checks the cartridge locally before moving it.
3. Launch the game. A new installation starts at 640 x 480 with stereo sound.

The default data folder is `/media/fat/games/pinedra/pilotwings64/`. Collection stores the original
dump as `pilotwings64.rom` and the extractor creates `pilotwings64.dat` there. Scores are saved in
`pilot-full.eep`. Keep a backup of the cartridge dump and save.

The left stick steers and the right stick controls the camera. On standard XInput pads the south
and east buttons are A and B, the left and right bumpers are Z and R, and Start pauses.
The player's cartridge supplies the graphics, levels, sound and music. There is no separate
configuration file or external music folder. See the port repository for build and licence details.

## Graphics and frame rate

Normal is the default. The game relies on vertical sync for timing and follows Collection's
choice of sync source. The start animation follows the player's setting.

In **Pilotwings 64 > Settings**, Normal uses 640 x 480 with MSAA and the original detail
distances. Enhanced defaults to 1024 x 768 at 4:3 or 1280 x 720 at 16:9, 25 percent farther
model transitions and MSAA off. Set 30 or 60 fps on either preset. The simulation stays at 60 Hz.

Both presets default to 60 fps with mipmaps and analogue camera enabled.

**Show advanced** opens the Enhanced tab. Set the size, detail, mipmaps, MSAA and analogue
camera here. Selecting 640 x 480 with 16:9 requests anamorphic HDMI fill for this core.
Back returns to the main settings. Choices are saved in `settings/pilotwings64.cfg`.
Normal preserves the Enhanced choices. **Restore defaults** resets only the Advanced tab.

Use Collection's standard shortcut to follow its analogue sync preference and CRT geometry.
The renderer shares one view on both outputs. The selected internal resolution leaves
the user's 15 kHz scan mode alone.

## Texture filtering

Bilinear is the default. With the GPU clock at 125 MHz and the separate
[three-point core](../threepoint/README.md) installed, choose **Texture filter**
in the game's settings. Collection updates the normal Pilotwings 64 shortcut.
Both choices use the same game, controller setup and save. Selecting 100 MHz
uses the standard GPU and preserves the filter preference for later.

Three-point is experimental. The image passed Pinedra's release constraints
but missed setup at its actual 125 MHz clock. Return to Bilinear if unstable.
