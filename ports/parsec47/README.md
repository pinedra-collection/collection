# PARSEC47

Kenta Cho's (ABA Games) shooter of 2003: endless stages made at random.

This is a fan port by sukoshi1507, not made by ABA Games. It is made with respect for the independent spirit of the
game and the work of its author.

## Upstream

- The game: <https://github.com/M-HT/parsec47>, M-HT's version for D 2 and SDL2, commit `5ed5ed3b`, BSD 2-Clause (`LICENSE-PARSEC47.txt`).
- libBulletML (shinichiro.h): the sources in <https://github.com/ledyba/noiz2sa>, commit `15a73922`, folder
  `src/bulletml/`.
- The licences of the libraries in the program: `LICENSES-libraries.txt`.
- The port's own repository, with the release the game's files come from:
  <https://github.com/sukoshi1507/parsec47-pinedra>.

## The patch

`parsec47-pinedra.patch`, under the game's licence:

- The D-pad works, Start pauses, Select leaves a paused game.
- The game saves your score and the parsec reached only at game over. If you quit
  before then, the run does not count. The game checks both the original and current
  score formats (10 and 20) for incomplete records, invalid menu choices and locked starting
  points before using the saved selection.
- Barrages are loaded in the order of their names, not the disk's.
- Retro lines combine consecutive squares in each row or column into a single rectangle. The original stair steps and random flashes are preserved.
- A shorter sound buffer.

## This folder

| File | What |
|---|---|
| `build.sh` | Clones the sources at their pins, applies the patch and builds the program |
| `parsec47-pinedra.patch` | The changes to the game |
| `bulletml_d.cpp` | The C functions through which the game uses libBulletML |
| `run.sh` | The start script |
| `LICENSE-PARSEC47.txt`, `LICENSES-libraries.txt` | The licences, which go beside the program |
| `VERSION` | The port's version |

## Building

```sh
./build.sh work parsec47             # from the repository's top: the runtime, Pinedra Collection, this port
bash ports/parsec47/build.sh work    # this port alone, once work/runtime/ is there
```

Out: `WORKDIR/parsec47-mister/`, for `/media/fat/pinedra/parsec47/`.

The game is written in D. The build adds Debian's cross compiler `gdc-10-arm-linux-gnueabihf` to the build container,
as an image of its own, `pinedra-arm-d`. D's runtime library is linked into the program, so the MiSTer needs nothing
more.

## On the MiSTer

Get the game downloads the zip of the port's release 0.1.2 (5 MB), checks its SHA-256 and takes the folder
`pinedra/parsec47/data` out of it into the data folder, `/media/fat/games/pinedra/parsec47/` unless the player moved
it. These are the author's files as the repository above has them. The program and start script in that zip belong to
the port's standalone package and are not used. The scores (p47.prf) are beside the files.

| | Pad | Keyboard |
|---|---|---|
| Move, choose the difficulty | D-pad or left stick | Arrows |
| Shoot, start | A, Y | Z |
| Slow down and special; change the mode in the title | B, X | X |
| Pause | Start | P |
| Back to the title | Select, while paused | |
| Quit | QUIT in the title, or MiSTer's menu | Esc |

**Resolution** is 640 x 480 without a setting. It goes up to 1280 x 720: larger sizes ran at 52 pictures a second
(1280 x 1024) down to 39 (1920 x 1080). **Vertical sync** is on by default. **Show FPS** is the driver's counter. The
Music Player is not supported: the music lies in one folder with the sound effects. In play it runs at 59 to 60
pictures a second at every size offered, with the processor at 800 MHz.
