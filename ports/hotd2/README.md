# The House of the Dead 2 (arcade and Dreamcast)

230-v's port, <https://github.com/230-v/hotd2-pinedra>: the games' own programs on the MiSTer's ARM. The
[Pinedra SPEC VR2 core](https://github.com/pinedra-collection/pinedra-gpu-spec-vr2) draws for them. The programs hold none
of the games' code: they translate the player's own copy while they run. One entry for both versions, laid out as Crazy
Taxi's (`ports/crazytaxi/README.md` has the pattern).

| File | What |
|---|---|
| `build.sh` | Downloads the pinned package, checks its SHA-256 and writes `source.txt` |
| `run.sh` | Starts the version chosen on the game's page |
| `prepare.sh` | Makes the arcade game's data from the two zips (about a minute, 210 MB); marks each version's folder as ready |
| `osd.txt` | The game's lines in MiSTer's OSD: save states, region, aiming, memory card, cheats |
| `install_test.sh` | The install rules, on made-up files |

What a player needs: `hotd2.zip` (the USA version) and `hod2bios.zip` as MAME has them, or the image of the US Dreamcast
disc (MK-51002, V1.001), a `.gdi` with its tracks. Other discs are refused.

Saves, settings and save states are in the game's data folder and go with it when it is moved. Not tested on a CRT or with a
real light gun.

The Version row is a line in `ports/config/config.c` (`VR2_VERS`), beside Crazy Taxi's.
