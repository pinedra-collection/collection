# Crazy Taxi (Pinedra's ports)

Sega's arcade game of 1999 for the NAOMI board and its Dreamcast version of 2000, each as a program of its own on
the MiSTer's ARM: the game's program turned back into C and built to run natively, without emulating the machine.
The [Pinedra SPEC VR2 core](https://github.com/pinedra-collection/pinedra-gpu-spec-vr2) draws for them as the
machines' graphics chip did. The ports have repositories of their own, and Pinedra Collection offers their MiSTer
packages as released there. Nothing of them is built or carried here.

One entry in Pinedra Collection holds both versions. It is the first title laid out this way, and the pattern for
the next: a port with a release of its own that installs and behaves as Pinedra's own titles do.

## Upstream

- The arcade game: <https://gitlab.com/catallo/crazy-taxi-naomi-port>.
- The Dreamcast game: <https://gitlab.com/catallo/crazy-taxi-dreamcast-port>, the
  [crazy-taxi-decomp](https://github.com/consolesplayingconsoles/crazy-taxi-decomp) project's decompilation and its
  native port, carried to the core.
- Each README says what the port stands on and what is whose.
- The releases Pinedra Collection installs: each port's MiSTer package, pinned by its SHA-256 in `build.sh`. A
  package holds the program and a script that prepares the data folder, the arcade one also a recording for the
  attract mode. Nothing of the ROM set, the BIOS or the disc is in them.

## This folder

| File | What |
|---|---|
| `VERSION` | The entry's own version, which Pinedra Collection shows |
| `build.sh` | Downloads the two pinned packages, checks their SHA-256 and writes `source.txt` |
| `run.sh` | Pinedra's start script: it starts the version chosen on the game's page |
| `prepare.sh` | Makes a version's files from the player's own, with the ports' `prepare.py`: Pinedra Collection runs it after the install and before a Launch of a version whose files are not made, `run.sh` for a folder filled by hand |

## Building

`build.sh WORKDIR` (or `./build.sh work crazytaxi` from the repository's top) downloads the two packages and checks
them against the pinned SHA-256. Out: `WORKDIR/crazytaxi-mister/` with `run.sh`, `VERSION` and `source.txt` (a line
a package, `URL SHA256 SIZE unpack FOLDER`), for `/media/fat/pinedra/crazytaxi/` on the MiSTer. The packages stay
outside that folder: Pinedra's release carries the three small files alone.

## How Pinedra Collection installs and starts it

- **Install game files** takes what it finds in the install folder into the game's data folder,
  `games/pinedra/crazytaxi`: `crzytaxi.zip` and `naomi.zip`, both, into `arcade/`; the Dreamcast disc's image, a
  `.chd`, or a `.gdi` or a `.cue` with its track files, with Crazy Taxi in its name, or a folder of that name that
  holds a `.gdi` or `.cue`, into `dc/disc`. Either version is enough. The other can be installed later (the page's install row offers it).
- **The programs** come with the game's engine step (`pinedra_engine.py install crazytaxi`): after the folder's own
  files it downloads the packages `source.txt` names, checks their SHA-256 and unpacks them into
  `pinedra/crazytaxi/arcade` and `pinedra/crazytaxi/dc`, plain files alone. `pinned.txt` lists what the packages
  gave. No script of a package runs at the install. The MiSTer has to be online for this step.
- **The game's files are made** right after that, in the same window: `prepare.sh` runs each version's
  `prepare.py`. The arcade game's makes the ROM board's image, the BIOS ROM and the machine as the BIOS hands it to
  the game from the two zip files, in about half a minute; the Dreamcast game's takes the disc's files out of the
  image. A ROM set of another revision, or one that lacks a file, is told there. The SPEC VR2 core shows nothing
  before a program's first frame, so this is not left to the game's first start, which would be a black screen for
  that time. `run.sh` still does it for a data folder that was filled by hand.
- **A disc image put straight into the install folder** comes with its tracks: the install reads the `.gdi` or
  `.cue` and takes the files it names from beside it, whatever they are called (`track01.bin`, `track02.raw`,
  `track03.bin` in most dumps). A sheet that an older Pinedra Collection took without them gets them at the next
  install or Launch, from the install folder.
- **A version whose files could not be made** (a full card, a set of another revision, a disc of another region)
  has no `prepared` file in its folder. Launch then makes them first, in Pinedra Collection's window
  (`pinedra_engine.py prepare crazytaxi VERSION`), and shows the reason where that fails again. A start that fails
  for another reason brings Pinedra Collection's error screen with the log's last lines. The programs end with a
  status and a last line of their own for a core that stops answering (6) and for one that did not start at its
  load (7).
- **The core** is `pinedra/vr2core/Pinedra SPEC VR2.rbf` (`ports/vr2core`), a folder the SPEC VR2 titles share. It
  comes with the first of them.
- **Its page** has Version, which lists the versions whose files are there, and Analog video. The picture is the
  game's 640 x 480, so there is no Resolution row.
- **Launch.** The shortcut loads the core as "p_Crazy Taxi" (`cores.txt`'s fourth field), and the daemon starts
  `run.sh`, which reads the page's Version (`version=` in `settings/crazytaxi.cfg`) and takes the other version
  where the chosen one's files are not there. The game starts with the processor at the clock chosen in Settings.
- **Leaving.** The OSD's Quit to Pinedra Collection. The game ends when its core is taken away.
- **Update.** A new pin here reaches a player with Pinedra's update. Pinedra Collection fetches its packages
  while it runs, by itself and in the background: a line at the bottom, "Updating Crazy Taxi", says how far it
  is, and the game's picture says UPDATING until its programs are there (`bgu_next`, `pinedra_engine.py pinned
  crazytaxi`). Nothing is asked of the player, and the game shows no UPDATE. Until Pinedra Collection has fetched
  them, the game starts with the programs it has, from MiSTer's menu too, and for good with Check for updates
  Off, so `run.sh` and `prepare.sh` have to work with the programs of the pin before. Without a network the
  game's page says so, and the next start of Pinedra Collection tries again. The files made from the player's
  own stay as they are. The daemon holds a start of the game back while the engine is still unpacking.
- **Delete** removes the data folder and the unpacked programs. Move works as for Pinedra's other titles.

There is no setup script of a port's, no main program of its own, no section in `MiSTer.ini` and no entry under
`_Other`.

## The game data

The player's own.

- The arcade game: MAME's `crzytaxi.zip` (the game's ROM set) and `naomi.zip` (the NAOMI BIOS set, of which the
  game takes `epr-21576h.ic27`). `prepare.py` finds each ROM by its CRC-32, so a set with other file names is taken
  too, and says which file is missing or another revision. The game keeps its settings and scores in `arcade/`
  (`eeprom.bin`, `sram.bin`).
- The Dreamcast game: the European release's disc, "Crazy Taxi (Europe) (En,Ja)". The program is built from that
  release's code, and `prepare.py` knows the disc by its program file. Another release's image is told and not
  unpacked. A `.chd` is read too, one file alone (about a minute and a half on the MiSTer against less than half a
  minute from a `.gdi`). In `dc/disc` a `.gdi` wins over a `.cue`, a `.cue` over a `.chd`. Not read, each told with
  `chdman extractcd` as the way out: a `.chd` packed with Zstandard, one that needs a parent, one from before
  version 5. Saves go to `dc/vmu`,
  the game's memory card.
