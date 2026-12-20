# Crazy Taxi Arcade (Pinedra's port)

Sega's arcade game of 1999 for the NAOMI board, as a program of its own on the MiSTer's ARM: the game's program
turned back into C and built to run natively, without emulating the board. The
[Pinedra SPEC VR2 core](https://github.com/pinedra-collection/pinedra-gpu-spec-vr2) draws for it as the board's
graphics chip did. The port has a repository of its own, and Pinedra Collection offers its MiSTer package as
released there. Nothing of it is built or carried here.

It is the first title laid out this way, and the pattern for the next: a port with a release of its own that
installs and behaves as Pinedra's own titles do.

## Upstream

- <https://gitlab.com/catallo/crazy-taxi-naomi-port>. Its README says what it stands on and what is whose.
- The release Pinedra Collection installs: `VERSION` here, its MiSTer package `crazytaxi-mister-VERSION.tar.gz`,
  pinned by its SHA-256 in `build.sh`. The package holds the program, a script that prepares the data folder and
  a recording for the attract mode. Nothing of the ROM set or the BIOS is in it.

## This folder

| File | What |
|---|---|
| `VERSION` | The port's release that the catalogue names |
| `build.sh` | Downloads the pinned package, checks its SHA-256 and writes `source.txt` |
| `run.sh` | Pinedra's start script for the game |

## Building

`build.sh WORKDIR` (or `./build.sh work crazytaxi` from the repository's top) downloads the release's package and
checks it against the pinned SHA-256. Out: `WORKDIR/crazytaxi-mister/` with `run.sh`, `VERSION` and `source.txt`
(`URL SHA256 SIZE unpack`), for `/media/fat/pinedra/crazytaxi/` on the MiSTer. The package stays outside that
folder: Pinedra's release carries the three small files alone.

## How Pinedra Collection installs and starts it

- **Install game files** takes `crzytaxi.zip` and `naomi.zip` from the install folder into the game's data folder,
  `games/pinedra/crazytaxi`, as they are.
- **The program** comes with the game's engine step (`pinedra_engine.py install crazytaxi`): after the folder's own
  files it downloads the package `source.txt` names, checks its SHA-256 and unpacks it into `pinedra/crazytaxi`,
  plain files alone. `pinned.txt` there lists what the package gave. No script of the package runs at the install.
  The MiSTer has to be online for this step.
- **The core** is `pinedra/vr2core/Pinedra SPEC VR2.rbf` (`ports/vr2core`), a folder the SPEC VR2 titles share. It
  comes with the first of them.
- **Launch.** The shortcut loads that core as "p_Crazy Taxi Arcade" (`cores.txt`'s fourth field), and the daemon
  starts `run.sh`. Its first start runs the package's `prepare.py`, which makes the ROM board's image, the BIOS ROM
  and the machine as the BIOS hands it to the game from the two zip files, in about half a minute. Then the game
  starts, with the processor at the clock chosen in Settings.
- **Its page** has Analog video. The picture is the game's 640 x 480, so there is no Resolution row.
- **Leaving.** The OSD's Quit to Pinedra Collection. The game ends when its core is taken away.
- **Update.** A new `VERSION` and pin here reach a player with Pinedra's update. The game then counts as not
  installed until its Launch has fetched the new package.
- **Delete** removes the data folder and the unpacked program. Move works as for Pinedra's other titles.

There is no setup script of the port's, no main program of its own, no section in `MiSTer.ini` and no entry under
`_Other`.

## The game data

The player's own: MAME's `crzytaxi.zip` (the game's ROM set) and `naomi.zip` (the NAOMI BIOS set, of which the
game takes `epr-21576h.ic27`). `prepare.py` finds each ROM by its CRC-32, so a set with other file names is taken
too, and says which file is missing or another revision. The game keeps its settings and scores in the data
folder (`eeprom.bin`, `sram.bin`).
