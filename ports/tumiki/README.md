# TUMIKI Fighters

Kenta Cho's (ABA Games) shooter of 2004: shoot toys made of building blocks and catch the pieces, which stick to your
plane and shoot with it.

This is a fan port by sukoshi1507, not made by ABA Games. It is made with respect for the independent spirit of the
game and the work of its author.

## Upstream

- The game: <https://github.com/M-HT/tumiki_fighters>, M-HT's version for D 2 and SDL2, commit `e05fc53f`, BSD 2-Clause (`LICENSE-TUMIKI-Fighters.txt`).
- libBulletML (shinichiro.h): the sources in <https://github.com/ledyba/noiz2sa>, commit `15a73922`, folder
  `src/bulletml/`.
- The licences of the libraries in the program: `LICENSES-libraries.txt`.
- The port's own repository, with the release the game's files come from:
  <https://github.com/sukoshi1507/tumiki-pinedra>.

## The patch

`tumiki-pinedra.patch`, under the game's licence:

- The D-pad works, Start pauses, Select leaves a paused game.
- The game saves the ranking at game over and after the final bonus, before the ending animation.
  Returning to the title after a victory does not enter the same score twice.
- Incomplete ranking files and invalid stage numbers fall back to the default ranking.
- A shorter sound buffer.

## This folder

| File | What |
|---|---|
| `build.sh` | Clones the sources at their pins, applies the patch and builds the program |
| `tumiki-pinedra.patch` | The changes to the game |
| `bulletml_d.cpp` | The C functions through which the game uses libBulletML |
| `run.sh` | The start script |
| `LICENSE-TUMIKI-Fighters.txt`, `LICENSES-libraries.txt` | The licences, which go beside the program |
| `VERSION` | The port's version |

## Building

```sh
./build.sh work tumiki             # from the repository's top: the runtime, Pinedra Collection, this port
bash ports/tumiki/build.sh work    # this port alone, once work/runtime/ is there
```

Out: `WORKDIR/tumiki-mister/`, for `/media/fat/pinedra/tumiki/`.

The game is written in D. The build adds Debian's cross compiler `gdc-10-arm-linux-gnueabihf` to the build container,
as an image of its own, `pinedra-arm-d`. D's runtime library is linked into the program, so the MiSTer needs nothing
more.

## On the MiSTer

Get the game downloads the zip of the port's release 0.1.2 (5 MB), checks its SHA-256 and takes the folder
`pinedra/tumiki/data` out of it into the data folder, `/media/fat/games/pinedra/tumiki/` unless the player moved it.
These are the author's files as the repository above has them. The program and start script in that zip belong to the
port's standalone package and are not used. The scores (tf.prf) are beside the files.

| | Pad | Keyboard |
|---|---|---|
| Move | D-pad or left stick | Arrows |
| Shoot, start | A, Y | Z |
| Slow down, pull the pieces in | B, X | X |
| Pause | Start | P |
| Back to the title | Select, while paused | |
| Quit | MiSTer's menu | Esc |

**Resolution** is 640 x 480 without a setting. Every size is offered, up to 1920 x 1080. **Vertical sync** is on by
default. **Show FPS** is the driver's counter. The Music Player is not supported: the music lies in one folder with
the sound effects. In play it runs at 60 pictures a second at every size up to 1440 x 1080 and at 56 at 1920 x 1080,
with the processor at 800 MHz.
