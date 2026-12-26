# Sunstreak

sukoshi1507's own arcade racer (2026), a game for the browser, in their native port for the Pinedra GPU: eight
worlds against the clock, a Grand Tour with eight routes, rival races, sprints against a ghost and five bonus
games. The game's rules and screens stay in JavaScript, which quickjs-ng runs. The road, the sprites and the
synthesizer are C. The picture is drawn in software and handed to SDL2's renderer as a texture each frame, which
SDL2's OpenGL renderer draws with the Pinedra driver.

## Upstream

- The port: <https://github.com/sukoshi1507/sunstreak-pinedra>, commit `c38d44a8` (release v1.0.1). No licence is
  stated yet.
- quickjs-ng: <https://github.com/quickjs-ng/quickjs>, commit `f7a7f074`, MIT. `build.sh` puts its licence beside
  the programs.

No patches: the port's source is built as it is.

## This folder

| File | What |
|---|---|
| `build.sh` | Clones both at their pins and builds the two programs |
| `run.sh` | The start script |
| `hd.sh` | `run.sh` for the HD edition |
| `title.png` | The game's title screen, for its page in Pinedra Collection (the author's own picture) |
| `VERSION` | The port's version |

## Building

```sh
./build.sh work sunstreak             # from the repository's top: the runtime, Pinedra Collection, this port
bash ports/sunstreak/build.sh work    # this port alone, once work/runtime/ is there
```

The resolution is fixed at compile time, so the same source gives two programs: `sunstreak` (320 x 200) and
`sunstreak-hd` (640 x 360). Out: `WORKDIR/sunstreak-mister/`, for `/media/fat/pinedra/sunstreak/`. They need
libc, libm, libpthread and SDL2.

## On the MiSTer

Two entries in Pinedra Collection share one folder, as Doom's games do. Get the game downloads the entry's zip from
the port's release, checks its SHA-256 and takes four files out of it (`game.js`, `game.dat.gz`, `audio.dat.gz`,
`sizes.dat.gz`) into the data folder, `/media/fat/games/pinedra/sunstreak/` unless the player moved it:

| Entry | Files | Zip |
|---|---|---|
| Sunstreak | `sd/` | `SUNSTREAK-1.0.1-MiSTer-SD.zip` |
| Sunstreak HD | `hd/` | `SUNSTREAK-1.0.1-MiSTer-HD.zip` |

The program and start script in those zips belong to the port's standalone package and are not used. The scores
and settings (`sunstreak.json`) and up to eight ghosts lie beside the two folders, and both editions use them.

**A new version changes the programs and the files together:** the commit in `build.sh`, `VERSION`, and the two
entries in `install.c`'s `DEMOS`.

- **Resolution** is the screen's size, 640 x 480 without a setting. The picture is enlarged into it: Sunstreak's
  at 4:3, Sunstreak HD's at 16:9, so with black bars at 640 x 480. Soft Display in the game's menu smooths it.
- **Vertical sync** is on by default. **Show FPS** is the driver's counter. There is no Textures row: the game has
  one texture, its whole picture.
- **Controller:** the left stick or the D-pad steers, A or R is the gas, B, X or L the brake, Start pauses, Select
  goes back.
- **Music Player:** not supported. The music is notes for the game's own synthesizer, not audio files.
