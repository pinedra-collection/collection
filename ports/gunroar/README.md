# Gunroar

Kenta Cho's (ABA Games) shooter of 2005: a gunboat on an endless sea against ships and shore batteries, in the modes
Normal, Twin Stick, Double Play and Mouse (Down in the title picks one).

This is a fan port by sukoshi1507, not made by ABA Games. It is made with respect for the independent spirit of the
game and the work of its author.

## Upstream

- The game: <https://github.com/M-HT/gunroar>, M-HT's version for D 2 and SDL2, commit `e9637628`, BSD 2-Clause (`LICENSE-Gunroar.txt`).
- The licences of the libraries in the program: `LICENSES-libraries.txt`.
- The port's own repository, with the release the game's files come from:
  <https://github.com/sukoshi1507/gunroar-pinedra>.

## The patch

`gunroar-pinedra.patch`, under the game's licence:

- The D-pad works, Start pauses, Select leaves a paused game.
- The score and replay are saved as soon as the game ends. Leaving with Esc or changing cores
  during the game-over screen keeps the completed run. Abandoning a game in progress leaves
  the last completed replay on disk.
- Incomplete score files and invalid game modes fall back to defaults. A damaged replay is
  skipped at startup. Score formats 13 and 14 and replay format 11 are supported.
- Music is loaded in the order of its names: the first piece is the boss's.
- Full screen by default, a shorter sound buffer, less work for D's garbage collector.

## This folder

| File | What |
|---|---|
| `build.sh` | Clones the sources at their pins, applies the patch and builds the program |
| `gunroar-pinedra.patch` | The changes to the game |
| `run.sh` | The start script |
| `LICENSE-Gunroar.txt`, `LICENSES-libraries.txt` | The licences, which go beside the program |
| `VERSION` | The port's version |

## Building

```sh
./build.sh work gunroar             # from the repository's top: the runtime, Pinedra Collection, this port
bash ports/gunroar/build.sh work    # this port alone, once work/runtime/ is there
```

Out: `WORKDIR/gunroar-mister/`, for `/media/fat/pinedra/gunroar/`.

The game is written in D. The build adds Debian's cross compiler `gdc-10-arm-linux-gnueabihf` to the build container,
as an image of its own, `pinedra-arm-d`. D's runtime library is linked into the program, so the MiSTer needs nothing
more.

## On the MiSTer

Get the game downloads the zip of the port's release 0.1.2 (5 MB), checks its SHA-256 and takes the folder
`pinedra/gunroar/data` out of it into the data folder, `/media/fat/games/pinedra/gunroar/` unless the player moved it.
These are the author's files as the repository above has them. The program and start script in that zip belong to the
port's standalone package and are not used. The scores (gr.prf) and the last replay (replay/) are beside the files.

| | Pad | Keyboard |
|---|---|---|
| Move | D-pad or left stick | Arrows |
| Fire guns (hold: keep the direction), choose | A, Y | Z |
| Lance | B, X | X |
| Next mode, in the title | Down | Down |
| Pause | Start | P |
| Back to the title | Select, while paused | Esc |

**Resolution** is 640 x 480 without a setting. It goes up to 1280 x 720: from 1280 x 1024 on the game ran at 30 to 38
frames a second. **Vertical sync** is on by default. **Show FPS** is the driver's counter. The Music Player plays the
four pieces in `sounds/musics/`.
