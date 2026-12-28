# Torus Trooper

Kenta Cho's (ABA Games) shooter of 2004: down a winding tunnel against the clock, where a hit costs fifteen seconds
and points and bosses give time back.

This is a fan port by sukoshi1507, not made by ABA Games. It is made with respect for the independent spirit of the
game and the work of its author.

## Upstream

- The game: <https://github.com/M-HT/torus_trooper>, M-HT's version for D 2 and SDL2, commit `39269318`, BSD 2-Clause (`LICENSE-Torus-Trooper.txt`).
- libBulletML (shinichiro.h): the sources in <https://github.com/ledyba/noiz2sa>, commit `15a73922`, folder
  `src/bulletml/`.
- The licences of the libraries in the program: `LICENSES-libraries.txt`.
- The port's own repository, with the release the game's files come from:
  <https://github.com/sukoshi1507/torustrooper-pinedra>.

## The patch

`torustrooper-pinedra.patch`, under the game's licence:

- The D-pad works, Start pauses, Select leaves a paused or finished game.
- Scores are saved at each game over, first thing on leaving, and never half written.
- The last replay is kept whichever way the game-over screen is left.
- Barrages and music are taken in the order of their names, not the disk's.
- The renderer batches the tunnel panels, edges and sparks. During play it also simplifies distant wing outlines, sparks, ordinary player shots and the wire grid on closed sections of the tunnel. Replays use full detail. Set `TT_FULL_DETAIL=1` in the launch environment for full detail during play too. Collision shapes and enemy bullet patterns are unchanged.
- A damaged score file gives the starting values, and a damaged replay is left out.
- A shorter sound buffer.

## This folder

| File | What |
|---|---|
| `build.sh` | Clones the sources at their pins, applies the patch and builds the program |
| `torustrooper-pinedra.patch` | The changes to the game |
| `bulletml_d.cpp` | The C functions through which the game uses libBulletML |
| `run.sh` | The start script |
| `LICENSE-Torus-Trooper.txt`, `LICENSES-libraries.txt` | The licences, which go beside the program |
| `VERSION` | The port's version |

## Building

```sh
./build.sh work torustrooper             # from the repository's top: the runtime, Pinedra Collection, this port
bash ports/torustrooper/build.sh work    # this port alone, once work/runtime/ is there
```

Out: `WORKDIR/torustrooper-mister/`, for `/media/fat/pinedra/torustrooper/`.

The game is written in D. The build adds Debian's cross compiler `gdc-10-arm-linux-gnueabihf` to the build container,
as an image of its own, `pinedra-arm-d`. D's runtime library is linked into the program, so the MiSTer needs nothing
more.

## On the MiSTer

Get the game downloads the zip of the port's release 0.1.2 (6 MB), checks its SHA-256 and takes the folder
`pinedra/torustrooper/data` out of it into the data folder, `/media/fat/games/pinedra/torustrooper/` unless the player
moved it. These are the author's files as the repository above has them. The program and start script in that zip
belong to the port's standalone package and are not used. The scores (tt.prf) and the last replay (replay/) are beside
the files.

| | Pad | Keyboard |
|---|---|---|
| Steer, choose the grade and level | D-pad or left stick | Arrows |
| Speed up | Up | Up |
| Shoot (hold), start | A, Y | Z |
| Charge shot (hold, let go); in the title, watch the last game | B, X | X |
| Pause | Start | P |
| Back to the title | Select, while paused or when the game is over | Esc |
| Quit | MiSTer's menu | Esc in the title |

**Resolution** is 640 x 480 without a setting. It goes up to 1280 x 720: larger sizes ran at 53 pictures a second
(1280 x 1024) down to 41 (1920 x 1080). **Vertical sync** is on by default. **Show FPS** is the driver's counter. The
Music Player plays the four pieces in `sounds/musics/`. In play with the processor at 800 MHz it runs at 56 to 60
pictures a second on average at every size offered. The course is made at random: one busy run averaged 46, and in the
busiest parts it can fall below 40 for a moment; the game keeps its pace.
