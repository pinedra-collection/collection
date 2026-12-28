# Noiz2sa

Kenta Cho's (ABA Games) shooter of 2002: plain shapes, dense curtains of bullets and green stars that are worth more
when taken in a row.

This is a fan port by sukoshi1507, not made by ABA Games. It is made with respect for the independent spirit of the
game and the work of its author.

## Upstream

- The game: <https://github.com/ledyba/noiz2sa>, ledyba's SDL2 version, commit `15a73922`, BSD 2-Clause (`LICENSE-Noiz2sa.txt`).
- libBulletML (shinichiro.h): its sources are in the same repository, `src/bulletml/`.
- The licences of the libraries in the program: `LICENSES-libraries.txt`.
- The port's own repository, with the release the game's files come from:
  <https://github.com/sukoshi1507/noiz2sa-pinedra>.

## The patch

`noiz2sa-pinedra.patch`, under the game's licence:

- At 640×480 the playfield and the two side panels use separate textures. Only changed
  panels are uploaded. The title and scaled output use a full frame.
- The smoke effect reuses two buffers and looks up the horizontal and vertical offsets
  separately. ARM NEON processes 16 pixels at a time. Other builds use the scalar path.
- Barrages are loaded in the order of their names, so that a stage is the same on every disk.
- Scores are saved at game over, at stage clear, and on exit.
  The game writes a temporary file before replacing the previous one. Truncated files and invalid
  menu selections fall back to the defaults.
- Buttons for a pad, pause included; a shorter sound buffer.
- A piece of music that cannot be read no longer silences the effects.

## This folder

| File | What |
|---|---|
| `build.sh` | Clones the sources at their pins, applies the patch and builds the program |
| `Makefile` | The program's objects, for `build.sh` and for a PC build |
| `noiz2sa-pinedra.patch` | The changes to the game |
| `run.sh` | The start script |
| `LICENSE-Noiz2sa.txt`, `LICENSES-libraries.txt` | The licences, which go beside the program |
| `VERSION` | The port's version |

## Building

```sh
./build.sh work noiz2sa             # from the repository's top: the runtime, Pinedra Collection, this port
bash ports/noiz2sa/build.sh work    # this port alone, once work/runtime/ is there
```

Out: `WORKDIR/noiz2sa-mister/`, for `/media/fat/pinedra/noiz2sa/`.

## On the MiSTer

Get the game downloads the zip of the port's release 0.1.3 (13 MB), checks its SHA-256 and takes the folder
`pinedra/noiz2sa/data` out of it into the data folder, `/media/fat/games/pinedra/noiz2sa/` unless the player moved it.
These are the author's files, except that the seven pieces of music were encoded again: the runtime's SDL2_mixer can't
read their Vorbis form of 2002. The program and start script in that zip belong to the port's standalone package and
are not used. The scores (noiz2sa.prf) are beside the files.

| | Pad | Keyboard |
|---|---|---|
| Move | D-pad or left stick | Arrows |
| Shoot, choose | A or Y | Z |
| Slow down | B or X | X |
| Pause | Start or Select | P |
| Leave | MiSTer's menu | Esc |

**Resolution** offers 640 x 480, the size the picture is drawn at, and 240p for a 15 kHz CRT. **Vertical sync** is on
by default. **Show FPS** is the driver's counter. The Music Player is not supported: the music lies in one folder with the sound effects. The picture is drawn
by the processor: 59 to 60 a second at level 10, at 800 MHz and at 1000 MHz.
