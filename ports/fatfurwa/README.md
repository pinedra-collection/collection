# Fatal Fury - Wild Ambition (Tourniquet's port)

SNK's 3D fighting game for its Hyper Neo Geo 64, first released in 1999: the arcade game's own program, run on the
MiSTer's ARM, with the [Pinedra HyperNG64 core](../hng64core/) as the board's graphics hardware. The program and how
it starts are in [`hng64`](../hng64/), which the board's games share. This folder has what is this game's own.

| | |
|---|---|
| The set, by MAME 0.289's name | `fatfurwa`, "Fatal Fury: Wild Ambition / Garou Densetsu: Wild Ambition (rev.A)" |
| Players | 1 or 2 |
| The cabinet's controls | 8-way joystick, 4 buttons |

## This folder

| File | What |
|---|---|
| `run.sh` | Starts the shared program with this game |
| `prepare.sh` | Has the shared `roms.py` make the images from the player's set: after the install, and at a start without them |
| `buttons.txt` | The game's names for the buttons |
| `osd.txt` | The game's own lines in MiSTer's OSD |
| `build.sh` | Lays these files into `WORKDIR/fatfurwa-mister/` |

## The game data

The player's own: `fatfurwa.zip` and the BIOS set `hng64.zip`, in the game's data folder. A full set has both in the
first. The ROMs are known by their CRC-32 (`../hng64/roms.py` lists them). The images made from them lie beside them,
and so does `nvram.sav`, the board's memory with the settings and scores.

The BIOS and the first settings are those of the export version, which has the game in English.

## The buttons

| Pinedra's button | Fatal Fury - Wild Ambition |
|---|---|
| A | Punch |
| B | Kick |
| X | Strong Attack |
| Y | Axis Shift |
| L | Pause |
| Select | Coin |
| Start | Start |
