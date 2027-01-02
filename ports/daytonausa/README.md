# Daytona USA (arcade and Dreamcast)

230-v's port, <https://github.com/230-v/Daytona-USA-pinedra>: the games' own programs on the MiSTer's ARM. The
[Pinedra SPEC VR2 core](https://github.com/pinedra-collection/pinedra-gpu-spec-vr2) draws for them. The programs hold none
of the games' code: they translate the player's own copy while they run. One entry for both versions, laid out as Crazy
Taxi's (`ports/crazytaxi/README.md` has the pattern).

| File | What |
|---|---|
| `build.sh` | Downloads the pinned package, checks its SHA-256 and writes `source.txt` |
| `run.sh` | Starts the version chosen on the game's page |
| `prepare.sh` | Nothing to make: marks each version's folder as ready |
| `osd.txt` | The game's lines in MiSTer's OSD: Reset, save states, cheats, region, picture |
| `install_test.sh` | The install rules, on made-up files |

What a player needs: `daytona.zip` as MAME has it (Revision A), or the image of the US Dreamcast disc (MK-51037, V1.004), a
`.gdi` with its tracks. Other regions' discs do not work yet and are refused.

Saves, settings and save states are in the game's data folder and go with it when it is moved. Not tested on a CRT.

The Version row is a line in `ports/config/config.c` (`VR2_VERS`), beside Crazy Taxi's.
