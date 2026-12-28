# rRootage

Kenta Cho's (ABA Games) shooter of 2003: one ship against huge battleships that the game generates, with their bullet
patterns written in BulletML. It has four modes, each with its own way to deal with the bullets. The game's own
OpenGL drawing is kept and runs on the Pinedra driver.

This is a fan port by sukoshi1507, not made by ABA Games. It is made with respect for the independent spirit of the
game and the work of its author.

## Upstream

- The game: <https://github.com/abagames/rrootage>, commit `1a4e316f`, BSD 2-Clause (`LICENSE-rRootage.txt`).
- libBulletML (shinichiro.h): the sources in <https://github.com/senquack/rRootage-for-Handhelds>, commit `8aae6338`,
  folder `bulletml-orig_with_double_math/`. Its licence and those of the libraries in it: `LICENSES-libraries.txt`.
- The port's own repository, with the release the game's files come from:
  <https://github.com/sukoshi1507/rrootage-pinedra>.

## The patch

`rrootage-pinedra.patch`, under the game's licence:

- SDL 1.2 to SDL2: the window, events, keyboard and controller.
- The bullet patterns are loaded in the order of their names, as on Windows: the stages' bosses depend on it.
- The projection matrix is taken off its stack each frame (it overflowed after some 30 frames).
- The scores are saved at game over, after the last boss's bonus and first thing at the end, so that quitting from the
  OSD keeps them. The game writes a temporary file and then replaces the old one. A damaged file gives the defaults.
- Start and Select pause, the shoulder buttons no longer do. The sound buffer is shorter.

## This folder

| File | What |
|---|---|
| `build.sh` | Clones both sources at their pins, applies the patch and builds the program |
| `Makefile` | The program's objects, for `build.sh` and for a PC build |
| `rrootage-pinedra.patch` | The changes to the game |
| `run.sh` | The start script |
| `LICENSE-rRootage.txt`, `LICENSES-libraries.txt` | The licences, which go beside the program |
| `VERSION` | The port's version |

## Building

```sh
./build.sh work rrootage             # from the repository's top: the runtime, Pinedra Collection, this port
bash ports/rrootage/build.sh work    # this port alone, once work/runtime/ is there
```

Out: `WORKDIR/rrootage-mister/`, for `/media/fat/pinedra/rrootage/`.

## On the MiSTer

Get the game downloads the zip of the port's release 0.1.4 (4 MB), checks its SHA-256 and takes the folder
`pinedra/rrootage/data` out of it into the data folder, `/media/fat/games/pinedra/rrootage/` unless the player moved
it. These are the author's files as his repository has them. The program and start script in that zip belong to the
port's standalone package and are not used. The scores are in `rr.prf` beside the files.

- **Controller:** the D-pad or the left stick moves, A or Y fires the laser, B or X is the mode's special and picks the
  mode in the menu, Start or Select pauses.
- **Resolution:** the game's Settings have this row, and every size in it works. The default is 640 x 480.
- **Vertical sync** is on by default. **Show FPS** is the driver's counter.
- **Music Player:** not supported. The three pieces lie in one folder with the sound effects.
