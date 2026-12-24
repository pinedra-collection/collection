# Chaos Field (hust's port)

MileStone's arcade shooter of 2004 for the NAOMI board, as a program of its own on the MiSTer's ARM: the game's
program turned back from its machine code into C and built to run natively, without emulating the arcade board. The
[Pinedra SPEC VR2 core](https://github.com/pinedra-collection/pinedra-gpu-spec-vr2) draws for it as the board's
graphics chip did. hust maintains the port and releases it on archive.org, and Pinedra Collection offers its
package as released there. Nothing of it is built or carried here.

It is laid out as Crazy Taxi is (`ports/crazytaxi/README.md`): a port with a release of its own that installs and
behaves as Pinedra's own titles do.

## Upstream

- <https://archive.org/details/chaosfield-mister>, by hust. Licence: AGPL 3.
- The release Pinedra Collection installs: `VERSION` here, its package for Pinedra Collection,
  `chaosfield-collection-VERSION.tar.gz` from that item, pinned by its SHA-256 in `build.sh`. The package holds the
  program, a note and the licences. Nothing of the GD-ROM or the BIOS is in it.
- The same item has the port's stand-alone package, `chaosfield-mister-VERSION.tar.gz`, for a MiSTer without
  Pinedra Collection: the same program with a setup script, a MiSTer main of its own and the core. Pinedra
  Collection uses none of that.

## This folder

| File | What |
|---|---|
| `VERSION` | The port's release, which Pinedra Collection shows |
| `build.sh` | Downloads the pinned package, checks its SHA-256 and writes `source.txt` |
| `run.sh` | Pinedra's start script for the game |
| `prepare.sh` | Makes the game's files from the player's own, with the program's `--unpack`: Pinedra Collection runs it after the install, `run.sh` for a folder filled by hand |

## Building

`build.sh WORKDIR` (or `./build.sh work chaosfield` from the repository's top) downloads the package and checks it
against the pinned SHA-256. Out: `WORKDIR/chaosfield-mister/` with `run.sh`, `prepare.sh`, `VERSION` and
`source.txt` (`URL SHA256 SIZE unpack`), for `/media/fat/pinedra/chaosfield/` on the MiSTer. The package stays
outside that folder: Pinedra's release carries the four small files alone.

## How Pinedra Collection installs and starts it

- **Install game files** takes `gdl-0025.chd` and `cfield.zip`, both, from the install folder into the game's data
  folder, `games/pinedra/chaosfield`, as they are, and `naomi.zip` with them if it is there (the NAOMI's BIOS, for a
  `cfield.zip` that does not hold it).
- **The program** comes with the game's engine step (`pinedra_engine.py install chaosfield`): after the folder's
  own files it downloads the package `source.txt` names, checks its SHA-256 and unpacks it into
  `pinedra/chaosfield`, plain files alone. `pinned.txt` lists what the package gave. No script of the package runs.
  The MiSTer has to be online for this step.
- **The game's files are made** right after that, in the same window: `prepare.sh` runs the program's own
  `--unpack`, which finds the game's image on the GD-ROM's dump, decrypts it with the key of the PIC in
  `cfield.zip` and writes the game's program image and the disc's files into `data/` of the data folder, with the test program and, if there is one, the BIOS, about
  380 MB, in two minutes. The program says a line at each twentieth, which is the window's progress. A dump that is
  not this disc's, or a zip without the PIC, is told there. `run.sh` still does it for a data folder that was
  filled by hand. Once `data/main.bin` is there the GD-ROM's two files are no longer read.
- **The core** is `pinedra/vr2core/Pinedra SPEC VR2.rbf` (`ports/vr2core`), the folder the SPEC VR2 titles share.
- **Its page** has Analog video and NAOMI BIOS. The picture is the game's 640 x 480.
- **NAOMI BIOS** (`naomi_bios=1` in `settings/chaosfield.cfg`, off by default): `run.sh` starts
  `chaosfield-naomi-vr2` in place of `chaosfield-vr2`: the board's BIOS, run natively, with its start screens and its
  system menu, then the game in the same program. Without the BIOS's files `run.sh` says so in the log and starts
  the game directly.
- **The test menu.** The Test switch (F2 on a keyboard) ends the game with 20; `run.sh` then runs
  `chaosfield-test-vr2`, the disc's own GAME TEST MENU, and the game again after it.
- **Launch.** The shortcut loads the core as "p_Chaos Field" (`cores.txt`'s fourth field), and the daemon starts
  `run.sh`. The game starts with the processor at the clock chosen in Settings.
- **The controls** are the pads and keys MiSTer's main program gives the core, read from the core's input ring as
  Pinedra's programs read them. A is the shot, B the sword, X the field change, Select the coin, Start starts.
  On a keyboard: the arrows, Z, X and C, 5 for a coin, 1 to start. MiSTer's own button mapping for the core's name
  changes them.
- **The picture.** The program draws a field a frame while the analog output is interlaced and whole frames
  otherwise. It cuts the triangles that reach past the screen at the screen's edge before it hands them to the
  core: the staff roll's froze the core's first betas when they came whole.
- **Leaving.** The OSD's Quit to Pinedra Collection: each of the three programs ends with 75 when its core is taken away. Start
  and Select held for two seconds end it too.
- **Update.** A new pin here reaches a player with Pinedra's update, and Pinedra Collection fetches its package
  when it starts, as Crazy Taxi's.
- **Delete** removes the data folder and the unpacked program. Move works as for Pinedra's other titles.

There is no setup script of the port's, no main program of its own, no section in `MiSTer.ini` and no entry under
`_Other`.

## The game data

The player's own: the arcade game's GD-ROM as MAME's `cfield` set has it, `gdl-0025.chd` and `cfield.zip` (the DIMM
board's PIC, `317-5102-com.pic`, and in MAME's merged and non-merged sets the NAOMI's BIOS; `naomi.zip` has it
otherwise). The game keeps its scores and settings in `saves/` of the data folder
(`backup.bin`).

## Not there yet

No performance overlay. The start animation is the core's, which `run.sh` plays before the program.

## Credits

The port is hust's work; report problems with the game itself to hust.
