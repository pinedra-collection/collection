# Virtual-On Oratorio Tangram (arcade and Dreamcast)

230-v's port, <https://github.com/230-v/Virtual-on-Pinedra>: the games' own programs on the MiSTer's ARM, without emulating
the machines. The [Pinedra SPEC VR2 core](https://github.com/pinedra-collection/pinedra-gpu-spec-vr2) draws for them. The
programs hold none of the games' code: they translate the player's own copy while it runs. One entry for both versions, laid
out as Crazy Taxi's (`ports/crazytaxi/README.md` has the pattern).

| File | What |
|---|---|
| `build.sh` | Downloads the pinned package, checks its SHA-256 and writes `source.txt` |
| `run.sh` | Starts the version chosen on the game's page |
| `prepare.sh` | Makes the arcade game's files from `vonot.zip` and `naomi.zip` (the ROM board as one image, the memory as the BIOS leaves it) |
| `osd.txt` | The game's lines in MiSTer's OSD: Reset, save states, cheats, region |
| `install_test.sh` | The install rules, on made-up files |

What a player needs: `vonot.zip` and `naomi.zip` as MAME names them (version 5.66), or the image of the US Dreamcast disc
(T13004N, V1.000), a `.gdi` with its tracks. Other regions' discs do not work yet and are refused.

Saves, settings and save states are in the game's data folder and go with it when it is moved.

The Version row is a line in `ports/config/config.c` (`VR2_VERS`), beside Crazy Taxi's. Not tested on a CRT.
