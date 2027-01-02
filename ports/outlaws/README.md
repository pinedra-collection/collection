# Outlaws

Andrea Bogazzi's [Outlaws branch of The Force Engine](https://github.com/asturur/TheForceEngine/tree/pinedra-outlaws)
runs the 1997 Western shooter with Pinedra 3D. This preview loads the nine
campaign maps. Enemy behaviour, some scripted puzzles, swimming and boss
encounters are still being worked on. A full playthrough has yet to be verified.

## Prepare both discs on your computer

Use your own English PC release. The tested images are raw Mode 1 tracks
with 2352-byte sectors. The installer expects converted files. The demo,
the remaster and a folder of LAB archives alone are insufficient.

With Git and Python 3.9 or newer, run the following from a terminal.
Replace /path/to/discs with the directory holding both BIN files.

```sh
git clone https://github.com/asturur/outlaws-mister.git
cd outlaws-mister
git checkout --detach b3b0d0e80db5d94559c670b1c96993a12313ed97
python3 scripts/prepare.py /path/to/discs/OUTLAWS_2.BIN --disc1 /path/to/discs/OUTLAWS_1.BIN
python3 scripts/test.py
```

For movies and CD music, put OUTLAWS_1.CUE and OUTLAWS_2.CUE beside their
BIN files, install FFmpeg and run this additional command. Allow about
2.3 GB for media alongside the 51 MB game.

```sh
python3 scripts/media.py /path/to/discs/OUTLAWS_1.BIN /path/to/discs/OUTLAWS_2.BIN
```

Copy the entire `game-data` folder into `/media/fat/pinedra/install/`.
Check that `game-data/story/OUTLAWS.RCS` is present. Select Outlaws and
choose **Install game files**. Collection reads the picture from OLWON.PCX
and lists the optional CD tracks in its music player. The default data
location is `/media/fat/games/pinedra/outlaws/`. Settings and saves live
under `user/` there.

## Controls

Use the left stick to move and the right to look. RT fires and LT uses
secondary fire. Tap D-pad down to load a round or hold to reload. Use the
shoulders to change weapons. A jumps, B runs, X crouches and Y interacts.
Face a door and press Y or E. Matching keys work automatically.

D-pad up opens the map, left toggles the rifle scope and right opens
inventory. Cycle items with the shoulders and use Y to select one.
L3 uses a doctor bag. L or F8 toggles the lantern.

Start pauses. Select opens TFE settings. Use the right stick to point and
R3 to click. Alt+F5 saves and Alt+F9 loads. Collection and the graphics
menu share seven modes from 640 × 360 to 1280 × 720, including the default
640 × 480. The graphics menu also offers filtering, lighting and bloom.

## Build

Run `bash build.sh WORKDIR outlaws` from the Collection root. The recipe
exports the pinned engine commit and builds it offline in pinedra-arm
with the same verified Zig compiler as Dark Forces. It uses Collection's
shared runtime. Building does not require either disc.
