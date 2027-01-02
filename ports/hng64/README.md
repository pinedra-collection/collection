# The Hyper Neo Geo 64's program

The program of the games of SNK's Hyper Neo Geo 64, [Fatal Fury - Wild Ambition](../fatfurwa/), [Buriki One](../buriki/),
[Samurai Shodown 64](../sams64/), [Samurai Shodown 64 - Warriors Rage](../sams64-2/), [Roads Edge](../roadedge/),
[Xtreme Rally](../xrally/) and [Beast Busters - Second Nightmare](../bbust2/): one folder that they share
(`ports/launcher/shared.txt`), `/media/fat/pinedra/hng64/` on the MiSTer. It runs the arcade game's own program, the
board's processors, sound and memory on the ARM, and the [Pinedra HyperNG64 core](../hng64core/) draws. A game's own
folder has its start scripts, its buttons' names and its lines in the OSD.

- The port: <https://github.com/ppriest/hng64-pinedra>, compiled by `build.sh` at the commit pinned there. It needs no
  game data to build.
- It draws the start animation itself, reads the pads and the keyboard from the core, and shows a performance overlay.

| File | What |
|---|---|
| `build.sh` | Compiles the program and lays this folder into `WORKDIR/hng64-mister/` |
| `start.sh` | Starts the program for one game, by MAME's name of its set |
| `prepare.sh`, `roms.py` | Make what the program reads from the player's ROM set, once |
| `roms_test.sh` | `roms.py`'s test, on made-up ROMs |

## The start

`start.sh` finds the game's data folder (`settings.sh`), makes the images where they are missing and sets the processor's
clock to the player's choice, which it puts back at the end. The game's thread has CPU 0 to itself while the game runs,
in a cpuset partition, `/tmp/hng64cg`. Everything else, the sound too, has CPU 1.

| Pinedra Collection's setting | Here |
|---|---|
| Processor clock | Set by `start.sh` |
| Performance overlay | On with Compact and with Detailed, the same overlay for both. F9 switches it |
| Start animation | The program plays it, once after a core load. Off with the setting |
| TV game mode | The program reads `all.cfg`'s `tv_game=` and asks the TV itself, as Pinedra's driver does, a second and a half after its start. Taken back when the game ends |
| Quit to Pinedra Collection | The program ends by itself. `start.sh` waits for the daemon to load Pinedra Collection |
| Aspect ratio, Analog video (on a game's page too), 15 kHz lines, 15 kHz refresh, VSync follows, CRT picture position, CRT flicker filter | The core takes them from the daemon, by its notes |
| CRT visible area | Does not reach the core |
| Resolution, Vertical sync, Frame rate, Textures | Do not reach the core: a game's page does not have them |

It ends with 75 when another core was loaded.

## The OSD's lines

Each title has its lines in its `osd.txt`. The daemon puts them into the core and exports `PND_OSD_MAP`, by which the
program finds each line's bits: a line's name is the same there and in the program's `src/port/input.c`.

## The images

`roms.py SET FOLDER` finds each ROM by its CRC-32 in the zips of the data folder, so a merged, a split and a full set all
work, and says which one is missing. The names and checksums are those of MAME 0.289's `snk/hng64.cpp`. Every image is
written under another name and then renamed, `prg.bin` last. Images that are there are left alone. Pinedra Collection has
them made at the end of the install, and its progress moves by a step for each 4 MB on the card. `nvram.bin`, which only
Fatal Fury has, is the set's first settings. The program writes `nvram.sav` beside it.
