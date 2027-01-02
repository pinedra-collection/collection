# Star Wars TIE Fighter

One launcher supports the 1995 Collector's CD and 1998 Windows edition
using [OpenTIE](https://github.com/elyosh/OpenTIE) and
[the MiSTer port](https://github.com/asturur/opentie-mister).
The build runs the pinned port's build script on clean Git exports with
the Collection runtime. It includes no game files.

## Installation

Use **Install game files** on copies of your extracted game folders.
It moves matching files from `pinedra/install/`. Supply either or both.

* `1995/` holds STRINGS.DAT, VGA.PAC, fonts, MISSION, RESOURCE, CP320,
  CP640, RES320, RES640, VOICE and ASTREAM. Keep the LFD and GMD files
  for adaptive AdLib music.
* `1998/` has the same layout plus IVFILES with the Windows models.

Keep subfolders intact. The importer skips pilots, executables and CD
tracks. It does not unpack disc images or the 1994 floppy edition.
Pilots and configuration live under the game's `user/` directory.
With both editions a fresh install uses 1998 rooms and flight with 1995
iMUSE. A 1998-only installation has no adaptive music. External MIDI
is unsupported. There is no separate Collection music player for these
formats. The tile shows the title screen from libretro-thumbnails.

## Controls

Press Esc or Select for game, video and input settings. Start pauses.
Shift+Esc sends the game's Escape. Use the shoulder buttons or Tab to
change tabs. Choose the flight engine separately from the rooms. Classic
keeps the original resolution. Modern accelerates the 1998 scene and
offers optional effects. The 1995 renderer uses software. The Collection
launcher starts at 640×480 until a resolution is saved in the game.
Higher modes up to 1440×1080 are available. 1080 is experimental.

Training has been tested on MiSTer. Full campaigns, extensive combat and
all camera changes still need playtesting. See the [port notes](https://github.com/asturur/opentie-mister#controls-and-video).
