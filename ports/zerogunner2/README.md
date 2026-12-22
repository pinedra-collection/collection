# Zero Gunner 2 (Tourniquet's port)

Psikyo's helicopter shooter of 2001 for Sega's NAOMI board, as a program of its own on the MiSTer's ARM: the game's
program turned back into C and built to run natively, without emulating the machine. The [Pinedra SPEC VR2 core](https://github.com/pinedra-collection/pinedra-gpu-spec-vr2)
draws for it as the board's graphics chip did. The port has a repository of its own, and Pinedra Collection offers
its MiSTer package as released there. Nothing of it is built or carried here. It is laid out as
[Giga Wing 2](../gigawing2/), Tourniquet's other port, is.

## Upstream

- The port: <https://gitlab.com/DecompRecomp/zerogunner2-recomp>. Its `docs/STATUS.md` says how it is made
  and what has been checked.
- The release Pinedra Collection installs: the port's program-only package, `zerogunner2-collection-<version>.tar.gz`,
  pinned by its SHA-256 in `build.sh`. It holds the program, the Pinedra SDK's libraries it runs with (`lib/`), and
  `prepare.py`, which checks the player's ROM set. Nothing of the ROM set is in it.

## This folder

| File | What |
|---|---|
| `VERSION` | The entry's own version, which Pinedra Collection shows |
| `build.sh` | Downloads the pinned package, checks its SHA-256 and writes `source.txt` |
| `run.sh` | Pinedra's start script |
| `prepare.sh` | Checks the player's ROM set with the port's `prepare.py`: Pinedra Collection runs it after the install, `run.sh` for a folder filled by hand |

## Building

`build.sh WORKDIR` (or `./build.sh work zerogunner2` from the repository's top) downloads the package and checks it
against the pinned SHA-256. Out: `WORKDIR/zerogunner2-mister/` with `run.sh`, `prepare.sh`, `VERSION` and `source.txt`,
for `/media/fat/pinedra/zerogunner2/` on the MiSTer. The package stays outside that folder.

## How Pinedra Collection installs and starts it

- **Install game files** takes `zerogu2.zip` from the install folder into the game's data folder,
  `games/pinedra/zerogunner2`. No BIOS set is needed.
- **The program** comes with the game's engine step: Pinedra Collection downloads the package `source.txt` names,
  checks its SHA-256 and unpacks it into `pinedra/zerogunner2/port`. The MiSTer has to be online for this step.
- **The ROM set is checked** right after that (`prepare.sh`, a few seconds): each ROM by its CRC-32, so a set with
  other file names is taken too, written out under MAME's names in `roms/zerogu2/`. A missing file or one of another
  revision is told there.
- **The core** is `pinedra/vr2core/Pinedra SPEC VR2.rbf` (`ports/vr2core`), shared with the other SPEC VR2 titles.
- **Launch.** The shortcut loads the core as "p_Zero Gunner 2" (`cores.txt`'s fourth field), and the daemon starts
  `run.sh`. The game runs with the processor at the clock chosen in Settings: its own `cpu_mhz` (1000 MHz in
  `zg2.ini`) counts only for a start without Pinedra Collection. At 800 MHz more frames of the busiest stage (7) come
  late than at 1000 MHz. It ends with its own status for a
  core that stops answering (6) and one that did not start (7), with the log's last line saying so, and 75 when
  another core was loaded.
- **The port's settings** (region, coins, free play, sync, volume) are in `zg2.ini` in the data folder, written at
  the first start.
- **Leaving.** The OSD's Quit to Pinedra Collection.
- **Delete** removes the data folder and the unpacked program.

## The game data

The player's own: MAME's `zerogu2.zip`. The game keeps its settings and scores in the data folder (`zg2.sram`,
`zg2.eeprom`).
