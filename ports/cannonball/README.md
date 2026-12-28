# Cannonball (the OutRun engine)

Chris White's enhanced engine for Sega's 1986 arcade game OutRun, as a program of its own on the MiSTer's ARM: the game's
code runs natively, widescreen and at 60 fps, and its sprites are drawn by the Pinedra GPU. The port has a repository of
its own, and Pinedra Collection offers its MiSTer package as released there. Nothing of it is built or carried here. It
is laid out as [Lumines](../lumines/) is.

## Upstream

- The port: <https://github.com/zoharxero/cannonball-pinedra>. Its README says what it stands on and what is whose:
  [Cannonball](https://github.com/libretro/cannonball) (libretro's core at a pinned commit, with two patches), `lr_pnd`
  (the frontend that runs the core, derived from the libretro frontend of rossops' BennuGD_MiSTer, GPL-2.0) and
  Pinedra GPU's SDL2.
- The release Pinedra Collection installs: the port's program-only package, `cannonball-collection-<version>.tar.gz`,
  pinned by its SHA-256 in `build.sh`. It holds `lr_pnd`, the core, `prepare.py` (which lays out the player's ROM set)
  Cannonball's own `res/` files (tile patches) and the licences (`licenses/`). Nothing of the game is in it. The release
  also carries the source the program was built from (patched Cannonball, `lr_pnd` and the patches), which Cannonball's
  licence and the GPL ask for.
- Cannonball's licence lets it be redistributed, but not sold nor used commercially, and asks for the complete source of a
  modified build: see the port's `licenses/` and `NOTICE.md`.

## This folder

| File | What |
|---|---|
| `VERSION` | The entry's own version, which Pinedra Collection shows |
| `build.sh` | Downloads the pinned package, checks its SHA-256 and writes `source.txt` |
| `run.sh` | Pinedra's start script |
| `prepare.sh` | Lays out the player's ROM set with the port's `prepare.py`: Pinedra Collection runs it after the install, `run.sh` for a folder filled by hand |

## Building

`build.sh WORKDIR` (or `./build.sh work cannonball` from the repository's top) downloads the package and checks it against
the pinned SHA-256. Out: `WORKDIR/cannonball-mister/` with `run.sh`, `prepare.sh`, `VERSION` and `source.txt`, for
`/media/fat/pinedra/cannonball/` on the MiSTer. The package stays outside that folder.

## How Pinedra Collection installs and starts it

- **Install game files** takes the player's OutRun ROM set, a `.zip` named `outrun*.zip` (MAME's `outrun.zip`, or a Cannonball set
  such as "OutRun (CannonBall).zip"), from the install folder into the game's data
  folder, `games/pinedra/cannonball`, as `outrun.zip`.
- **The program** comes with the game's engine step: Pinedra Collection downloads the package `source.txt` names, checks
  its SHA-256 and unpacks it into `pinedra/cannonball/port`. The MiSTer has to be online for this step.
- **The ROM set is laid out** right after that (`prepare.sh`, about a minute with the music): each ROM is found by its
  CRC-32 and size, so a set with other file names is taken too, and written where the core reads it
  (`cannonball/` in the data folder). A missing file or one of another revision is told there. The Revision B set is the
  one that works. Optional in the same zip: the Japanese release's ROMs, and Cannonball's four music files
  (`track1.wav` to `track4.wav`, which Cannonball plays).
- **Launch.** The shortcut loads the core as "p_Cannonball" (`cores.txt`), and the daemon starts `run.sh`. The window is
  the size chosen in Pinedra Collection (640 x 480 without one); the picture is 4:3 (widescreen off) in a 4:3 window and
  16:9 (widescreen) in a wider one. Select puts in a coin, Start
  starts, B accelerates, Y brakes, X and A shift gears, L changes the view; Select and Start together leave.
- **The game's settings** are in its own menu (Settings in the title screen, or Pause). Core options that Cannonball's
  menu does not keep can be put in `options.txt` in the data folder, one `key=value` a line (see the port's
  `options.txt.example`).
- **Leaving.** The OSD's Quit to Pinedra Collection.
- **Delete** removes the data folder and the unpacked program.

## The game data

The player's own: the OutRun Revision B ROM set (31 files; MAME's `outrun.zip`), and, if they want the original music,
the four `track*.wav` files, which are not part of the ROM set. The game keeps its scores and the core's save data in the
data folder.
