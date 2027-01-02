# Crisp Games

An unofficial fan port (portage de fan) by sukoshi1507 for Pinedra Collection.
The 16 games and C library by ABA Games are from [crisp-game-lib-portable at 7c318dc](https://github.com/abagames/crisp-game-lib-portable/tree/7c318dc87f1f6fb8cc03449613d8fdba73b380e9) under the MIT licence.

The [port's source, patch, tests and licences](https://github.com/sukoshi1507/aba-sdl2/tree/a01cffa4828d6f21b7c5c7ec5b1a412581a4d026/crisp) are in sukoshi1507's aba-sdl2 repository, pinned in build.sh. A change to a game is made there, then the pin moves here.

Run `bash ports/crisp/build.sh WORKDIR` with the Collection runtime in WORKDIR/runtime and the pinedra-arm image. The build fetches both repositories at full commit ids. It normalizes trailing whitespace and line endings before applying crisp.patch. WORKDIR/crisp-mister contains the executable, the launcher and the licences. All games are built in. SDL2 handles video, controls and scheduled audio.

The last eight games are C adaptations of [ABA Games’ JavaScript originals](https://github.com/abagames/crisp-game-lib-games/tree/cfb39d2f988feb5918eb83697145b5a35adabf58/docs), also under the MIT licence.

| Game | Controls |
|---|---|
| CYWALL | Tap to move to the next circle |
| GROWTH | Hold to grow, release to shrink |
| LLAND | Hold to thrust upwards |
| LIGHT DARK | Tap to change sides, hold to fly |
| ORBIT MAN | Tap to launch to the farthest planet on the guide line |
| BAMBOO | Tap to turn, hold to pass through stalks |
| NUMBER BALL | Hold to aim, release to land on the matching number |
| FLIP O | Tap to flip the paddles, break red blocks for extra balls |

## Controls

- Use the stick, D-pad or arrows to navigate. B or X on the keyboard moves down. Use A, Z or Enter to select.
- Follow the instructions on each title screen. A and B correspond to Z and X.
- Start or P pauses play and audio. Select or Esc returns to the game list and exits from the list.

The menu scrolls to the twenty-fourth game, FLIP O. The launcher defaults to 640 × 480 with vertical sync enabled. The view keeps each game's original aspect ratio.

Records are saved at game over, on return to the menu and on normal exit. The game closes scores.dat.tmp before replacing scores.dat in the data folder (default `/media/fat/games/pinedra/crisp/`). Failed writes are retried on the next save. Title demos do not earn records. The game accepts both 64-byte and 80-byte score tables and writes 96 bytes on the next record. Keep the 24 entries in menuGameList.c in the same order to preserve these scores.

## PC checks

The host test is `crisp/test.sh` in aba-sdl2. Its README describes it.
