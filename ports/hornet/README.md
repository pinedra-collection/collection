# The Hornet board's program

The program of the games of Konami's Hornet board, [Gradius IV](../gradius4/), [NBA Play By Play](../nbapbp/),
[Teraburst](../teraburst/) and [Thrill Drive](../thrilldrive/): one folder that they share (`ports/launcher/shared.txt`),
`/media/fat/pinedra/hornet/` on the MiSTer. It runs the arcade game's own program, the board's processors, sound and
memory on the ARM, and the [Pinedra Hornet core](../hornetcore/) draws. A game's own folder has its start scripts and
its buttons' names.

- The port: <https://github.com/ppriest/konamihornet-pinedra>, compiled by `build.sh` at the commit pinned there. It
  needs no game data to build.
- It draws the start animation itself, reads the pads and the keyboard from the core, and shows a performance overlay.

| File | What |
|---|---|
| `build.sh` | Compiles the program and lays this folder into `WORKDIR/hornet-mister/` |
| `start.sh` | Starts the program for one game, by MAME's name of its set |
| `prepare.sh`, `roms.py` | Make what the program reads from the player's ROM set, once |
| `eeprom/` (in the build) | The boards' default settings memory, from the port's repository. Below |
| `roms_test.sh` | `roms.py`'s test, on made-up files |

## The start

`start.sh` finds the game's data folder (`settings.sh`), makes the images where they are missing and sets the processor's
clock to the player's choice, which it puts back at the end. The program puts the game's thread on core 0 and its
others on core 1. The port's own launcher also keeps every other program off core 0. `start.sh` does not: they would get
next to no time beside MiSTer's main program, and ssh did not answer.

| Pinedra Collection's setting | Here |
|---|---|
| Processor clock | Set by `start.sh` |
| Performance overlay | On with Compact and with Detailed, the same overlay for both. F9 switches it |
| Start animation | The program plays it, once after a core load. Off with the setting |
| TV game mode | The program reads `all.cfg`'s `tv_game=` and asks the TV itself, as Pinedra's driver does, a second and a half after its start. Taken back when the game ends |
| Quit to Pinedra Collection | The program ends by itself. `start.sh` waits for the daemon to load Pinedra Collection |
| Aspect ratio, Analog video, 15 kHz lines, 15 kHz refresh, VSync follows, CRT picture position, CRT flicker filter | The core takes them from the daemon |
| CRT visible area | `settings.sh`'s `PND_SAFE`, which the program gives to the core |
| Analog video on a game's page | The core takes it from the daemon |
| Resolution, Vertical sync, Frame rate, Textures | Do not reach the core: a game's page does not have them |

With Monitor Type at 24KHz and Analog video at Auto, the 15 kHz lines and refresh, the flicker filter and the visible area
do nothing. With Analog video at 31 kHz a game draws its 24 kHz picture whatever Monitor Type says, for HDMI too, from its
next start or reset. VSync follows decides only whether HDMI waits for frames. By the core's notes, not tried here.

It ends with 75 when another core was loaded.

## The OSD's lines

Each title has its lines in its `osd.txt`. The daemon puts them into a core of interface level 22 and exports
`PND_OSD_MAP`, by which the program finds each line's bits: a line's name is the same there and in the program's
`src/port/input.c`. The core reads one line itself, Monitor Type, at the first line's bit, 25, so that line stays first.
Teraburst's Sinden border is the core's too, at a bit it has fixed (`border @77`): the program does not get that line.
A core of a lower level keeps its own menu, and without `PND_OSD_MAP` the program reads that menu's bits.

## The images

`roms.py SET FOLDER` finds each ROM by its CRC-32 in the zips of the data folder, so a merged, a split and a full set all
work, and says which one is missing. The names and checksums are those of MAME 0.289's `konami/hornet.cpp`. Every image
is written under another name and then renamed, `prgrom.bin` last. Images that are there are left alone.

`nvram.bin`, the board's battery-backed memory, is not made from the zips: `roms.py` copies it from the build's `eeprom/`.
These four files come from the port's repository. They were read from the port's saves after a first start, so they hold
what the games wrote there, without the clock. MAME's sets have such files too, but with those each game stops at its
first start, in MAME as well, until the test switch is pressed: they have the game's ID and no valid settings.

The program writes `nvram.sav` beside `nvram.bin` with the settings and scores, and reads it first. `roms.py` never
touches it.

## Limits

- NBA Play By Play has two of the cabinet's four players.
- Teraburst's sights are moved with a pad or a mouse. Light guns are untested.
