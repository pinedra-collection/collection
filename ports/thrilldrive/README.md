# Thrill Drive (Tourniquet's port)

Konami's racing game for its Hornet board (GE713UF), first released in 1998: the arcade game's own program,
run on the MiSTer's ARM, with the [Pinedra Hornet core](../hornetcore/) as the board's graphics hardware. The
program and how it starts are in [`hornet`](../hornet/), which the board's games share. This folder has what
is Thrill Drive's own.

| | |
|---|---|
| The set, by MAME 0.289's name | `thrilldgeu`, "Thrill Drive (ver GE713UFB)", a clone of `thrilld` |
| Players | 1 |
| The cabinet's controls | steering wheel, accelerator, brake, shifter |

## This folder

| File | What |
|---|---|
| `run.sh` | Starts the shared program with this game |
| `prepare.sh` | Has the shared `roms.py` make the images from the player's set: after the install, and at a start without them |
| `buttons.txt` | The game's names for the buttons |
| `osd.txt` | The game's own lines in MiSTer's OSD, for a core that takes them ([`hornet`](../hornet/)) |
| `build.sh` | Lays these files into `WORKDIR/thrilldrive-mister/` |

## The game data

The player's own: `thrilld.zip` of a merged set or `thrilldgeu.zip` of a full one, both of a split one, in the
game's data folder. The ROMs are known by their CRC-32 (`../hornet/roms.py` lists them). The images made from
them lie beside it, and so does `nvram.sav`, the board's memory with the settings and scores.

The board's default memory, `nvram.bin`, comes from the program's folder and not from the zip ([`hornet`](../hornet/)).
If it says backup data error at its first start, choose Service Mode in the OSD, then go down to Save and exit
and press Start.

## The buttons

| Pinedra's button | Thrill Drive |
|---|---|
| A | Accelerator |
| B | Brake |
| Y | Pause |
| L | Gear Down |
| R | Gear Up |
| Select | Coin |
| Start | Start |
