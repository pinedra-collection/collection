# Gradius IV (Tourniquet's port)

Konami's shoot 'em up for its Hornet board (GX837), first released in 1999: the arcade game's own program, run
on the MiSTer's ARM, with the [Pinedra Hornet core](../hornetcore/) as the board's graphics hardware. The
program and how it starts are in [`hornet`](../hornet/), which the board's games share. This folder has what
is Gradius IV's own.

| | |
|---|---|
| The set, by MAME 0.289's name | `gradius4`, "Gradius IV: Fukkatsu (ver JAC)" |
| Players | 1 or 2 |
| The cabinet's controls | 8-way joystick, 3 buttons |

## This folder

| File | What |
|---|---|
| `run.sh` | Starts the shared program with this game |
| `prepare.sh` | Has the shared `roms.py` make the images from the player's set: after the install, and at a start without them |
| `buttons.txt` | The game's names for the buttons |
| `osd.txt` | The game's own lines in MiSTer's OSD, for a core that takes them ([`hornet`](../hornet/)) |
| `build.sh` | Lays these files into `WORKDIR/gradius4-mister/` |

## The game data

The player's own: `gradius4.zip`, in the game's data folder. The ROMs are known by their CRC-32
(`../hornet/roms.py` lists them). The images made from them lie beside it, and so does `nvram.sav`, the
board's memory with the settings and scores.

The board's default memory, `nvram.bin`, comes from the program's folder and not from the zip ([`hornet`](../hornet/)).
If it says RTC checksum error at its first start, choose Service Mode in the OSD, then go up to the last line
and press Start on each of the three pages that follow. The second asks: choose Yes.

## The buttons

| Pinedra's button | Gradius IV |
|---|---|
| A | Power Up |
| B | Shot |
| X | Missile |
| Y | Pause |
| Select | Coin |
| Start | Start |
