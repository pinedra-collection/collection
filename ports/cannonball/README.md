# Cannonball (the OutRun engine)

Chris White's enhanced engine for Sega's 1986 arcade game OutRun, as a program of its own on the MiSTer's ARM: the game's
code runs natively, widescreen and at 60 fps (measured at 640 x 480 and 1280 x 720). The port has a repository of its own,
and Pinedra Collection offers its MiSTer package as released there. Nothing of it is built or carried here. It is laid
out as [Lumines](../lumines/) is.

## Upstream

- The port: <https://github.com/zoharxero/cannonball-pinedra>. Its README says what it stands on and what is whose:
  [Cannonball](https://github.com/djyt/cannonball) (djyt's SDL2 / OpenGL program at a pinned commit, with two small
  patches: leave cleanly and Insert coin from the OSD, and the D-pad steering while the analog mode is on) and Pinedra
  GPU's SDL2. No GPL frontend is in it.
- The release Pinedra Collection installs: the port's program-only package, `cannonball-collection-<version>.tar.gz`,
  pinned by its SHA-256 in `build.sh`. It holds the program, `prepare.py` (which lays out the player's ROM set),
  Cannonball's own `res/` files (tile patches, controller database) and the licences (`licenses/`). Nothing of the game is
  in it. The release also carries the source the program was built from (patched Cannonball and the patches), which
  Cannonball's licence asks for.
- Cannonball's licence lets it be redistributed, but not sold nor used commercially, and asks for the complete source of a
  modified build: see the port's `licenses/` and `NOTICE.md`.

## This folder

| File | What |
|---|---|
| `port.toml` | What Pinedra Collection and the documents say about the title, its install rule and its Free play row |
| `VERSION` | The entry's own version, which Pinedra Collection shows |
| `build.sh` | Downloads the pinned package, checks its SHA-256 and writes `source.txt` |
| `run.sh` | Pinedra's start script |
| `prepare.sh` | Lays out the player's ROM set with the port's `prepare.py`: Pinedra Collection runs it after the install, `run.sh` for a folder filled by hand |
| `osd.txt` | The game's own line in MiSTer's OSD: Insert coin |
| `buttons.txt` | The game's names for the pad's buttons, for Define buttons |
| `install_test.sh` | The install rule's test, on made-up files |

## Building

`build.sh WORKDIR` downloads the package and checks it against the pinned SHA-256. Out: `WORKDIR/cannonball-mister/`
with `run.sh`, `prepare.sh`, `osd.txt`, `buttons.txt`, `VERSION` and `source.txt`, for `/media/fat/pinedra/cannonball/`
on the MiSTer. The package stays outside that folder.

## How Pinedra Collection installs and starts it

- **Install game files** takes the player's OutRun ROM set, a `.zip` named `outrun*.zip` (MAME's `outrun.zip`, or a
  Cannonball set such as "OutRun (CannonBall).zip"), from the install folder into the game's data folder,
  `games/pinedra/cannonball`, as `outrun.zip`.
- **The program** comes with the game's engine step: Pinedra Collection downloads the package `source.txt` names, checks
  its SHA-256 and unpacks it into `pinedra/cannonball/port`. The MiSTer has to be online for this step.
- **The ROM set is laid out** right after that (`prepare.sh`, about a minute): each ROM is found by its CRC-32 and size, so
  a set with other file names is taken too, and written where the program reads it (`cannonball/` in the data folder). A
  missing file or one of another revision is told there. The Revision B set is the one that works.
- **Launch.** The shortcut loads the core as "p_Cannonball", and the daemon starts `run.sh`. The window is the size chosen
  in Pinedra Collection (640 x 480 without one); the picture is 4:3 in a 4:3 window and 16:9 in a wider one. The game's
  own settings file, `config.xml`, is kept in the data folder.
- **The controls.** R accelerates, L brakes (the triggers are analog), A shifts gear, X changes the view, Y puts in a coin,
  Select opens the game's menu and Start starts. The left stick steers; with the stick at rest, the D-pad steers too, at
  full lock at once, as Cannonball's libretro core does.
- **Free play** is a row of the game's page (on by default); `run.sh` writes it into `config.xml` at every start.
- **Insert coin** is a line of MiSTer's OSD (`osd.txt`).
- **Leaving.** The OSD's Quit to Pinedra Collection. The scores (`hiscores.xml`) are kept in the data folder.
- **Delete** removes the data folder and the unpacked program.

## The game data

The player's own: the OutRun Revision B ROM set (31 files; MAME's `outrun.zip`). The game's music is made by the program
from it. The player may add extra tracks of their own (WAV files, `custom_music` in `config.xml`).
