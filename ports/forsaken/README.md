# Forsaken on Pinedra

This experimental port uses the [ForsakenX community engine](https://github.com/ForsakenX/forsaken)
to run Probe Entertainment's 1998 Windows game, published by Acclaim.
The player supplies the PC disc. No game files or engine binaries are included here.

**Draft for review.** Stock Collection releases do not yet include this entry.
The steps below assume a Collection build containing this title and a local
engine build. See the build and licence notes below.

## Install on MiSTer

1. Allow 1.6 GB of free space on the game drive for staging and extraction.
   Keep a backup of your originals. Collection may move files out of its install folder.
2. Copy **one** source from the table into `/media/fat/pinedra/install/`.
   Wait for the copy to finish. Use a ZIP filename containing `Forsaken` so
   the installer can distinguish it from other games.
3. In **Pinedra Collection → Games → Forsaken**, choose **Install game files**.
   Leave the MiSTer running during extraction and verification. A disc ZIP
   can take several minutes on an SD card.
4. Select **Launch**.

| Source | Example inside the install folder |
| --- | --- |
| Disc ZIP with the US PC data track | `Forsaken (USA).zip` |
| ZIP of the complete PC Data folder | `Forsaken-PC.zip` |
| Original raw Track 01 BIN, 216,715,632 bytes | `Track 01.bin` |
| Equivalent US disc ISO, 188,704,768 bytes | `Forsaken.iso` |
| Complete installed PC folder | `Data/statsmessages.txt`, `Data/Levels/`, `Data/Textures/` and the rest of Data |

Keep ZIPs packed. CUE files and audio tracks are optional inside a ZIP.
For loose files copy the whole Data directory. Include the original CD's
Data/Levels if the PC installer left it on the disc. File names can be in
Windows case. The MiSTer runs the bundled extractor and import script.
No desktop preparation is required.

Only the US Windows CD data set has been verified. Modified files, other
editions with different data, console releases and the remaster are unsupported.
The importer checks the logical disc sectors or complete PC asset set, then
generates the four level lists before publishing the game directory.

### Storage and recovery

Collection stages the input under `/media/fat/games/pinedra/forsaken/incoming/`
and installs the game under `/media/fat/games/pinedra/forsaken/data/`.
A storage override changes the parent path. If extraction fails, check the
message, move the rejected input out of incoming and retry with one complete
source. Existing game data is never overwritten by the preparation script.
After a successful launch you may move incoming to a backup to reclaim space.
Keep configs, pilots, savegame and logs when updating. The tile uses the
player's data/pictures/s640x480.bmp.

## Optional desktop preparation

On a computer with Python 3.9 or later, choose **one** input below. All
formats must contain the original US Windows CD data. Use a new output
directory. You can pass the ZIP directly to the script without unpacking it.

| Input | What it must contain | Extra tools |
| --- | --- | --- |
| Installed game directory or ZIP | Complete original Data tree, including CD levels | None |
| Disc ZIP | Track 01 BIN or ISO, optionally alongside a CUE and audio tracks | unshield or Docker |
| Disc image | Raw Track 01 BIN or its 2048-byte-per-sector ISO | unshield or Docker |
| Extracted CD folder or ZIP | DATA1.CAB with Data/Levels beside it | unshield or Docker |

From the repository root, run one command, substituting your own path.

```sh
python3 ports/forsaken/prepare-disc.py "Forsaken (USA).zip" forsaken-us
python3 ports/forsaken/prepare-disc.py "/path/to/installed-game.zip" forsaken-us
python3 ports/forsaken/prepare-disc.py "/path/to/Forsaken/Data" forsaken-us
python3 ports/forsaken/prepare-disc.py "/path/to/Track 01.bin" forsaken-us
python3 ports/forsaken/prepare-disc.py "/path/to/Forsaken.iso" forsaken-us
```

For a ZIP of an installed PC game, include the Data directory with the
subfolders below. A parent folder is fine. The script normalises filename
case, skips executables and rebuilds the four level lists. If the original
installer left levels on the CD, copy Data/Levels from the disc into a
working copy of Data first. Use original files without mods. The script
checks the asset set before creating the output. Other regional editions,
the remaster and console versions are unverified and different data will
be rejected.

The reference BIN is 216,715,632 bytes with SHA-256
`b333365388e993325a5c885259c0307c53382491925dbd3ad378458ad8b8e509`.
Its ISO payload is 188,704,768 bytes. The importer checks the logical
sectors so rips with different padding can work.

Copy the resulting `forsaken-us` folder into `/media/fat/pinedra/install/`
instead of a disc image. The same rule as for a PC installation takes the
nested Data folder. The desktop-only marker can remain beside it.

The prepared tree contains 3,653 game files under data and one marker.
The layout is

```text
forsaken-us/
    forsaken-us.id
    data/
        bgobjects/
        enemies.txt
        levels/          (31 map folders plus mission.dat, battle.dat, levels.dat and splash.dat)
        models/
        offsets/
        pictures/
        sound/
        splash/
        statsmessages.txt
        textures/
```

## Play

Select **Single Player → Start**, then highlight **Start** below the level
name and confirm. Selecting the name opens the preview. Back closes it.
Map both sticks to MiSTer's first gamepad and press a button to assign it.

| Action | Controller | Keyboard and mouse |
| --- | --- | --- |
| Move and strafe | Left stick | WASD |
| Aim | Right stick | Mouse or arrows |
| Primary / secondary fire | RT or A / LT or B | Left / right mouse |
| Ascend / descend | RB / LB | Space / left Ctrl |
| Roll | D-pad left / right | Q / E |
| Boost | Left stick click | Left Shift |
| Drop mine | Right stick click | B |
| Cycle primary / secondary | X / Y | Page Down / Home |
| Pause | Start | Escape |
| Navigate, confirm, back | D-pad, A, B | Arrows, Enter, Escape |

**Stick settings** is in the pause menu and Setup Biker → Controls.
Each stick has a 50–200% sensitivity slider and separate X and Y inversion.
Back out to save with the pilot. Display output is fixed at 640×480.
Quit hands control back to Pinedra's launcher.

The generated missions use the presence of enemy files and alphabetical
order. Original progression, a complete playthrough, multiplayer, save
compatibility and full audio remain unverified. CD audio is omitted.

## Build and check

Use the repository's Linux build prerequisites including Docker. The default
review build compiles and links the game but packages only this README.
Collection CI publishes every *-mister folder. Keep the engine out of those
downloads until the upstream licence question is settled.

For a private local build, use a separate work directory and run

```sh
FORSAKEN_LOCAL_BUILD=1 ./build.sh "$PWD/work-local" forsaken
bash ports/forsaken/install_test.sh
bash ports/forsaken/prepare_test.sh
bash ports/config/tests/titles.sh
bash ports/config/tests/run.sh
```

The build generates the Collection tables and builds both Collection and
`work-local/forsaken-mister/`. The latter is the engine directory for
`/media/fat/pinedra/forsaken/`. Use a matching runtime and Collection build.
Copying only the engine into a stock release cannot add a catalogue row.
The host installer test uses stand-in files. The ARM input test is
`work-local/forsaken-build/controls-test`. Run it in a scratch directory on
MiSTer with LD_LIBRARY_PATH set to /media/fat/pinedra/lib. Optionally set
PX_TEST_PILOT to a copy of a WASD pilot for save and reload checks.

## Credits and redistribution review

- [ForsakenX/forsaken at 5b248702](https://github.com/ForsakenX/forsaken/tree/5b248702ae922c29f11435a3747a2479539440d2)
  supplies ProjectX, scripts and the upstream notices. The local changes
  cover ARM alignment, SDL and GL setup, BMP loading, controls and menus.
- [ForsakenX/forsaken-libs at fa51e42e](https://github.com/ForsakenX/forsaken-libs/tree/fa51e42e1dad31f3745d787cb04338fbd32fa44e)
  supplies Lua 5.1.4, LuaSocket 2.0.2 and ENet 1.2.5 (statically linked)
  and OpenAL Soft 1.14 headers. OpenAL, SDL and GL use the Pinedra runtime.
  The local package preserves the engine and dependency notices, including
  Daniel Aquino and Pim Goossens' Lua binding notices and the script headers.
- [unshield 1.5.1](https://github.com/twogood/unshield/tree/871c2bf9a5694e694abeeeceb034a687fd29b243)
  by David Eriksson and contributors extracts the verified cabinet on MiSTer.
  The package includes the MIT, Unicode and RSA Data Security, Inc. MD5
  Message-Digest Algorithm notices.
- The [upstream licence notice](https://github.com/ForsakenX/forsaken/blob/5b248702ae922c29f11435a3747a2479539440d2/LICENSE)
  and [licence FAQ](https://github.com/ForsakenX/forsaken/wiki/License-faq)
  distinguish community work from remaining original code. History for
  controls.c and title.c reaches the [initial import](https://github.com/ForsakenX/forsaken/commit/9fa7de8eabfacbe59565dbc0840c327123ce7dc5).
  GPL coverage of the entire engine has not been established. Review
  permission to redistribute before enabling public packaging.
