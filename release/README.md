# Pinedra Collection for MiSTer

Pinedra Collection brings games, apps and demos to the MiSTer: source ports
of classic PC games run on the MiSTer's ARM CPU, and Pinedra GPU, a 3D GPU
core for the MiSTer's FPGA (roughly OpenGL ES 1.1 class), renders every
frame. Each game gets its own entry in MiSTer's menu.

Each Pinedra Collection release ships the Pinedra GPU core and driver it was
tested with. Pinedra GPU stands on its own: developers can use the core and
the driver for their own programs (github.com/catallo/pinedra-gpu).

Pinedra is said "Pin-eh-dra". Its "Pi" sounds like the "Pi" in Pinterest,
not like the Pi in Raspberry Pi.

The name joins two words from 3D graphics. Pineda stands for Juan Pineda,
whose 1988 paper "A Parallel Algorithm for Polygon Rasterization" described
the way Pinedra's core fills triangles. Polyhedra are solid shapes with flat
faces, what 3D games are built from: the wireframe shapes turning behind
Pinedra Collection's pages are polyhedra.

Pinedra GPU (the core and the driver) and Pinedra Collection (the launcher and
its scripts) are open source.

This release has:

<!-- titles: guide_list -->
- A7Xpg (Kenta Cho, 2003)
- Abuse (Abuse 1.0.9, ported by Turbochop, drawn by Pinedra GPU's OpenGL ES 2 core)
- AREA2048 (Jumpei Isshiki, 2004)
- Bar Hop (gmloader-next, drawn by Pinedra GPU's OpenGL ES 2 core)
- Beast Busters - Second Nightmare (Tourniquet's port: the arcade game's
  own program, on the Pinedra HyperNG64 core)
- Blood with Cryptic Passage (WindyCityJess's port of NBlood)
- Border Down (hust's port: the arcade game's own program, drawn by the
  Pinedra SPEC VR2 core)
- Buriki One (Tourniquet's port: the arcade game's own program, on the
  Pinedra HyperNG64 core)
- Cash Cow DX (gmcnaught's port through Godot 4.3)
- Cave Story (NXEngine-evo)
- Celeste (the game's own Linux version on Mono 6.12, gmcnaught's port, drawn by
  Pinedra GPU's OpenGL ES 2 core)
- Chaos Field (hust's port: the arcade game's own program, drawn by the
  Pinedra SPEC VR2 core)
- Crazy Taxi, the arcade game and the Dreamcast game in one entry (the
  games' own programs, drawn by the Pinedra SPEC VR2 core)
- Crisp Games (ABA Games)
- Cursed Castilla, which is Maldita Castilla EX (gmloader-next, drawn by
  Pinedra GPU's OpenGL ES 2 core)
- Capcom vs. SNK Pro (gibletto's port, which Pinedra Collection installs from
  his GitHub)
- Resident Evil Code Veronica X (gibletto's port of the PS2 version)
- Star Wars: Dark Forces (The Force Engine, ported by Andrea Bogazzi)
- Daytona USA, the arcade game and the Dreamcast game in one entry (drawn by
  the Pinedra SPEC VR2 core)
- Donut Dodo (gmcnaught's port through Godot 3.5.2, drawn by Pinedra GPU's
  OpenGL ES 2 core)
- Doom (PrBoom+) with Doom II and Final Doom (The Plutonia Experiment and
  TNT: Evilution)
- Duke Nukem 3D (EDuke32)
- Fatal Fury - Wild Ambition (Tourniquet's port: the arcade game's own
  program, on the Pinedra HyperNG64 core)
- Giga Wing 2 (Tourniquet's port: the arcade game's own program, drawn by
  the Pinedra SPEC VR2 core)
- GLExcess, an OpenGL demo from 2001, and Voodoo Lights, a screensaver for
  3dfx's Voodoo from 1997
- Gradius IV (Tourniquet's port: the arcade game's own program, on the
  Pinedra Hornet core)
- Gunroar (Kenta Cho's shooter of 2005, sukoshi1507's port)
- Hexen with Deathkings of the Dark Citadel, and Heretic (dsda-doom)
- Homeworld (Gardens of Kadesh, ported by jschulbach)
- Ikaruga and Under Defeat (hust's ports, drawn by the Pinedra SPEC VR2 core,
  which Pinedra Collection installs from archive.org)
- KOF Neowave, The King of Fighters Neowave (Tourniquet's port: the arcade
  game's own program, drawn by the Pinedra SPEC VR2 core)
- Lumines and Lumines II (Tourniquet's ports: the PSP games' own programs,
  decompiled)
- Maldita Castilla (gmloader-next, drawn by Pinedra GPU's OpenGL ES 2 core)
- MDK (MDK SDL, ported by Andrea Bogazzi)
- Marvel vs. Capcom 2 and Capcom vs. SNK 2 (gibletto's ports, which Pinedra
  Collection installs from his GitHub)
- MechWarrior 2 (MW2-Port, drawn by the Pinedra SPEC VR2 core)
- NBA Play By Play (Tourniquet's port: the arcade game's own program, on
  the Pinedra Hornet core)
- Neverball (Neverball 1.6.0, drawn by Pinedra GPU's OpenGL ES 2 core)
- Noiz2sa (Kenta Cho's shooter of 2002, sukoshi1507's port)
- ROPES, INVORB, IMBALL and REFREV (One Button for All)
- Tomb Raider (OpenLara)
- Star Wars: X-Wing (OpenXW, ported by Andrea Bogazzi)
- OutRun 2006 Coast 2 Coast (ArkRetro's engine for the Dreamcast, built for
  the MiSTer and drawn by the Pinedra SPEC VR2 core)
- PARSEC47 (Kenta Cho's shooter of 2003, sukoshi1507's port)
- SINE CIRCUS, MAZTIC, SKI ZONE and DARUMATRON
- Pilotwings 64 (Turbochop's port, which Pinedra Collection installs from
  their GitHub)
- Power Stone 2 (kimchiman52's port: the Dreamcast game's own program, drawn
  by the Pinedra SPEC VR2 core)
- Plants vs. Zombies (PvZ-Portable in nullptr97j's fork, drawn by Pinedra
  GPU's OpenGL ES 2 core)
- Quake II (Yamagi Quake II) with The Reckoning, Ground Zero and the
  Quake II demo
- Quake III Arena (ioquake3) with Team Arena
- Quake (QuakeSpasm) with Scourge of Armagon and Dissolution of Eternity
- Roads Edge (Tourniquet's port: the arcade game's own program, on the
  Pinedra HyperNG64 core)
- rRootage (Kenta Cho's shooter of 2003, sukoshi1507's port)
- Samurai Shodown 64 (Tourniquet's port: the arcade game's own program,
  on the Pinedra HyperNG64 core)
- Samurai Shodown 64 - Warriors Rage (Tourniquet's port: the arcade
  game's own program, on the Pinedra HyperNG64 core)
- Sunstreak (sukoshi1507's own racing game, in their port)
- Super Geometry Dust (Turbochop's port, which Pinedra Collection installs
  from their GitHub)
- Teraburst (Tourniquet's port: the arcade game's own program, on the
  Pinedra Hornet core)
- Touhou 6, Touhou 7 and Animal Crossing (kimchiman52's ports, which
  Pinedra Collection installs from their GitHub)
- Thrill Drive (Tourniquet's port: the arcade game's own program, on the
  Pinedra Hornet core)
- Titanion (Kenta Cho, 2006)
- Torus Trooper (Kenta Cho's shooter of 2004, sukoshi1507's port)
- TUMIKI Fighters (Kenta Cho's shooter of 2004, sukoshi1507's port)
- Tyrian (OpenTyrian)
- Undertale (gmloader-next, drawn by Pinedra GPU's OpenGL ES 2 core)
- Virtua Fighter 4 - Final Tuned (Pinedra Edition) (Tourniquet's
  port: the arcade game's own program, drawn by the Pinedra SPEC VR2 core)
- Virtual-On Oratorio Tangram, the arcade game and the Dreamcast game in one
  entry (drawn by the Pinedra SPEC VR2 core)
- Virtua Tennis 2 (Tourniquet's port: the arcade game's own program, drawn
  by the Pinedra SPEC VR2 core)
- Xtreme Rally (Tourniquet's port: the arcade game's own program, on the
  Pinedra HyperNG64 core)
- Zero Gunner 2 (Tourniquet's port: the arcade game's own program, drawn by
  the Pinedra SPEC VR2 core)
- Z-LOCK (Jumpei Isshiki, 2005)
<!-- /titles -->

Pinedra Collection downloads the demo or the shareware episode of these games
for you ("Get the demo"):

<!-- titles: names get_demo -->
Doom, Duke Nukem 3D, Heretic, Quake III Arena and Quake.
<!-- /titles -->

"Get the game" downloads a whole game that its makers give away, or the files
it needs beside its port:

<!-- titles: names get_game -->
A7Xpg, Abuse, AREA2048, Bar Hop, Cave Story, GLExcess, Gunroar, Maldita
Castilla, Noiz2sa, PARSEC47, rRootage, Sunstreak, Super Geometry Dust,
Titanion, Torus Trooper, TUMIKI Fighters, Tyrian, Voodoo Lights and Z-LOCK.
<!-- /titles -->

More games are coming in later releases.

**Abuse** now uses the ES2 core from both Collection and the MiSTer menu.
An update keeps your existing game files, saves, settings, effects and music cache.
For a new installation, choose Get the game or put the contents of the 1.0.9
release's `share/abuse` directory in `games/pinedra/abuse` or its `data` subfolder.

This is a beta: please report anything that breaks (see "When something goes
wrong"). News and new versions: https://www.patreon.com/pinedragpu

## What you need

- A MiSTer (DE10-Nano) with an up-to-date setup (MiSTer main and Linux as
  installed by `update_all` or the downloader).
- For the full games and mission packs: the files from your own copy, from GOG,
  Steam or another shop, from your own disc or cartridge, or the arcade's ROM
  set. A game's page lists them (Install game files), and "Adding a game's
  files" below says for many games which versions work. The demos and the
  titles "Get the game" downloads need nothing else.
- Keyboard and mouse, or a controller.
- Any display the MiSTer can drive: HDMI, or analog video including 15 kHz
  CRTs. Games start at 640 × 480, which works everywhere.

## Installing

With update_all (MiSTer on the network):

1. Put `downloader_pinedra_gpu.ini` into the SD card's top folder (next to
   `downloader.ini`). Download it from https://github.com/pinedra-collection/db,
   or create it yourself with these two lines:

       [pinedra_gpu]
       db_url = https://raw.githubusercontent.com/pinedra-collection/db/main/pinedra_gpu.json.zip

   A drop-in from before December 2026 names
   `https://pinedra.ai/install/pinedra_gpu.json.zip`: that address keeps
   working as a mirror with the same files, so there is no need to change it.

2. Run `update_all` (or MiSTer's `downloader`). It fetches Pinedra's files
   and keeps them up to date on every later run. Nothing of Pinedra shows up
   in MiSTer's menu yet.
3. Once: Scripts, then `pinedra_setup`. It starts Pinedra's daemon and adds
   it to the MiSTer's startup (the daemon starts a game when its core
   loads), which update_all can't do.
4. MiSTer's menu now has a "Pinedra Collection" folder with Pinedra Collection
   and every game whose files are there.

Without a network, from the offline package (`pinedra_install.sh` and
`pinedra-gpu-VERSION.tar.gz` from the newest release on
https://github.com/pinedra-collection/collection/releases/latest, each release
with its own page there; https://pinedra.ai/releases/ mirrors them):

1. Copy `pinedra_install.sh` into the card's `Scripts` folder and
   `pinedra-gpu-VERSION.tar.gz` next to it (or into the card's top folder,
   or onto a USB drive).
2. On the MiSTer: Scripts, then `pinedra_install`. It takes a few minutes.
   It installs Pinedra and updates the games you have. The package stays on
   the card as `pinedra/package.tar.gz`, and Pinedra Collection takes a game's
   engine data from it when you install that game.

What Pinedra touches on the card: the `pinedra` folder (Pinedra's files, and
the engine data and cores of your games), `games/pinedra` (game data, saves and
settings), the filter line in the drop-in ini (which games update_all
fetches), the `_Pinedra Collection` menu folder (created by `pinedra_setup` or the
offline installer: a shortcut to Pinedra Collection and one per game whose files
are there), `Scripts/pinedra_setup.sh` (and `pinedra_install.sh` from the
package), and one line in `linux/user-startup.sh`. It doesn't touch
`MiSTer.ini`. All games run on one core, `pinedra/config/Pinedra Collection.rbf`:
each game's shortcut loads it under the game's own core name, `p_` plus the
game's name (`p_Quake`), so settings, controller maps and `MiSTer.ini`
sections of another project's core with the same name stay separate. A
`MiSTer.ini` section for one of the games uses that name (`[p_Quake]`, or
`+p_*` for all of them). The offline installer logs to `pinedra/install.log`.

## Adding a game's files

A game's engine data comes onto the card with the game: when you install its
files or its demo, Pinedra Collection installs the engine data too (a dialog
shows the progress), and from then on update_all keeps it up to date. Remove
a game's files and the next update_all removes its engine data. Copy the
files back by hand and Launch reads "Install". So the card only
holds and updates the games you actually have.

Demos can't ship with Pinedra, but for Quake II's, so Pinedra Collection
downloads them on the MiSTer ("Get the demo" on the game's page).

You can also install from a USB drive. Put the game's files, or the folder
they are in, at the top of the drive, connect it, and use "Install game
files" as usual. The files get copied and stay on the drive, while files in
the card's install folder get moved. A GOG setup file or a `.7z` archive on
the drive is unpacked on the card. MiSTer's own folders on the drive, such as
`games` or `PSX`, are not searched.

Start Pinedra Collection from the "Pinedra Collection" menu folder. The Games
page shows every game as a picture, made on the MiSTer from the game's own
files (Pinedra ships none), with a state tag in the corner when it can't start
yet. Pick one and press A (Enter) for its page: Launch starts it, Settings has
its options. For a game without its files, open it and choose Install game
files (for the Quake II demo: Settings, "Full game"): Pinedra Collection shows
which files it needs and the install folder, `pinedra/install` on the card.
Copy them there (over the network, or with the card in a PC), or put them at
the top of a USB drive and connect it, choose Install again, and the game gets
set up and shows up in the menu. Where a game's music comes separately, it
works the same way: the game's settings in Pinedra Collection then show "Music"
with Install.

The games you have played longest come first. Y (F on a keyboard) opens a
menu to sort them from A to Z or by what was added last, and to show only
your favorites, one kind of game (shoot 'em ups, fighting, platformers and
so on), the games of one system, the games one person ported, or the
installed ones. X makes the chosen game a favorite, with a star on its
picture, and X again takes it back. The playing time counts from the update
that brought this menu, and a start of less than a minute doesn't count.

Each game's files live in their own folder in `games/pinedra` on the card
(`/media/fat/games/pinedra/<game>`), together with its settings, saves and
screenshots. A game's folder in `games/pinedra` on a USB drive is found on
whichever drive holds it, as MiSTer finds a core's games: MiSTer can number
its USB drives differently after a restart. The `pinedra` folder only holds Pinedra's own files. In
Pinedra Collection, Settings, Storage, "Default games folder" picks where new installs go
(`games/pinedra` on the SD card or on a USB drive), and Settings, General,
"Menu folder" picks where the "Pinedra Collection" folder sits in MiSTer's menu (at
the top or inside one of its folders). Each game can also live somewhere
else: its settings in Pinedra Collection end with "Game files", which shows where it is,
and Move takes its files, saves included, to another drive (mission packs,
Team Arena and Doom's games move along with the game whose folder they
share). Delete next to it removes the game's files, saves included, after
asking: a game's mission packs or expansion go with it, the other games in
its folder (Doom II next to Doom) stay, and Pinedra's own settings for the
game stay. The engine data leaves with
the next update_all. Updating from a version before that moves each game's
files out of `pinedra` into `games/pinedra` once, by itself.

There are two ways to bring a game's files, and Pinedra Collection's Install lists the
files for each:

1. GOG's setup file, as is: Pinedra Collection unpacks it right on the MiSTer.
2. The folders of the game installed on a PC (GOG or Steam).

Files packed in a `.7z` archive can go into the install folder or onto the USB
drive as they are: Pinedra Collection unpacks the archive while it installs.

Mission packs need the full version of their game.

What each game needs, and what to know about it:

<!-- titles: guide -->
A7Xpg is a free PC game by Kenta Cho (ABA Games). Get the game downloads
`a7xpg-data-df72844f-v1.zip` from GitHub. No other files are needed.
For manual setup, copy the contents of its data folder to `games/pinedra/a7xpg/`.
Collect gold to become invincible, then chase enemies. A or Y starts. Any face button boosts. At the title B or X plays the last run.
Move with the D-pad or left stick. Start pauses or resumes. Select while paused returns to the title.
The game saves `a7xpg.prf` and `replay/last.rpl` in the same folder.
Fan port by sukoshi1507 for Pinedra Collection.

AREA2048 is a free PC game by Jumpei Isshiki (HELLO WORLD PROJECT). Get the game downloads
`area2048-data-6778f62c-v1.zip` from GitHub. No other files are needed.
For manual setup, copy the contents of its data folder to `games/pinedra/area2048/`.
Clear five areas before time runs out. A or Y confirms and fires. B or X fires a wide shot. At the title B or X plays the last run.
Move with the D-pad or left stick. Start pauses or resumes. Select while paused returns to the title.
The game saves `score.dat`, `config.dat` and `replay/last.rpl` in the same folder.
Fan port by sukoshi1507 for Pinedra Collection.

Bar Hop is Hypnotic Owl's free rhythm game of 2022 after Frogger: hop to the
bar and back home on seven days, in time with the music. "Get the game"
downloads it from PortMaster's port (17 MB), so the MiSTer has to be online for
it. The D-pad or the left stick hops, and A, B or Start confirms. Select goes
from a game back to the title, and from the title out of the game. The game's
site: https://hypnoticowl.itch.io/bar-hop

Beast Busters - Second Nightmare is Tourniquet's port of the arcade game, on
the Pinedra HyperNG64 core, which needs an SDRAM module. It needs MAME's
bbust2 set and the board's BIOS set: bbust2.zip and hng64.zip, as MAME 0.289
has them. A stick, the D-pad or a mouse aims. Light guns are untested. The OSD
has Service Mode, what aims, and a white border for Sinden light guns. Aspect
ratio, the analog video and the CRT settings are in Pinedra Collection's
Settings, Display. To leave, open the OSD and choose Quit to Pinedra
Collection.

Blood is WindyCityJess's port of NBlood, on the Pinedra GPU. It needs the files
of your own One Unit Whole Blood, version 1.21 (GOG's, or the CD's): `BLOOD.RFF`
(9,570,681 bytes), `SOUNDS.RFF` (28,552,775 bytes), `GUI.RFF`, `SURFACE.DAT`,
`BLOOD.INI` and `TILES000.ART` to `TILES017.ART`. On the CD these files are
packed inside its installer (`data.z`): install the game on a PC first and
copy the folder it was installed to. The shareware's and older
versions' files do not work, and the install leaves them where they are.
Cryptic Passage is installed from the same folder: `CRYPTIC.INI`, the `CP*.MAP`
files, `CPART07.AR_` and `CPART15.AR_`. The program is downloaded when you
install the game, so the MiSTer has to be online then. The game plays its MIDI
music; the CD's music is played from `blood02.ogg` to `blood09.ogg` in the
game's folder where you put them there, with Redbook Audio switched on in the
game's Options, Sound. The pad: the left stick moves, the right one looks; R or
R2 fires, L2 is the other fire, A jumps, B opens, L crouches, Y takes the next
weapon, X uses the item (X held with left or right picks it), Select is the
map, Start the menu, R3 turns around. The game sets the buttons at every start,
so a change in Options, Controls lasts until you leave; the picture's settings
(texture filter, models) are set at every start too. To leave, open the OSD and
choose Quit to Pinedra Collection. The port:
https://github.com/WindyCityJess/MiSTer-Boomer-Shooter-Collection

Border Down is hust's port of G.rev's arcade game, on the Pinedra SPEC VR2
core. It needs the arcade's GD-ROM as MAME's bdrdown set has it (Rev A):
`gdl-0023a.chd` and `bdrdown.zip`, both. It installs as Chaos Field does: its
program is downloaded, so the MiSTer has to be online, and then the game's
files are prepared, which takes a few minutes. A is the shot (hold it to keep
firing, tap it for homing shots), B the laser and X the ship's speed; Select
puts in a coin. NAOMI BIOS on the game's Settings starts it through the arcade
board's own start screens; it needs the BIOS, which is in MAME's bdrdown.zip
or in naomi.zip. To leave, open the OSD and choose Quit to Pinedra Collection.
hust's port: https://archive.org/details/borderdown-mister

Buriki One is Tourniquet's port of the arcade game, on the Pinedra HyperNG64
core, which needs an SDRAM module. It needs MAME's buriki set and the board's
BIOS set: buriki.zip and hng64.zip, as MAME 0.289 has them. The OSD has
Service Mode. Aspect ratio, the analog video and the CRT settings are in
Pinedra Collection's Settings, Display. To leave, open the OSD and choose Quit
to Pinedra Collection.

Cash Cow DX needs `CashCowDX.pck` from your own copy, from GOG or from Steam.
In GOG's Linux installer it is `data/noarch/game/CashCowDX.pck` (24,861,488
bytes): unpack the installer on a PC with `unzip` and copy the file into the
install folder or to the top of a USB drive. Pinedra Collection does not look
into the installer itself. With Steam, copy the file from the installed game's
folder (24,861,552 bytes. In Steam: Manage, Browse local files). Only the
version this port was made for works. The SHA-256 of GOG's file is
`4436b7509cab462f3efb1c56a0aba2997407ace231f6a16c35f4b1796d2d5b6c`, of Steam's
`42d24736b977e55827cb072dd567f5c8816f231c0cdc565be189bb0341b8ef8e`. The file of
another version stays where it is. Steam's achievements and online scores are
not there on the MiSTer. The D-pad or the left stick moves, B jumps and
confirms, A goes back and Start pauses. To leave, open the OSD and choose Quit
to Pinedra Collection. gmcnaught's port:
https://github.com/gmcnaught/cash.cow.dx-mister

Cave Story is freeware: "Get the game" downloads all of it, with Aeon Genesis'
English translation.

Celeste needs your own copy of itch.io's Linux download (DRM-free). Put its game
folder, with `Celeste.exe` (2,572,800 bytes), `FNA.dll` and `Content`, or those
three alone, into the install folder. Steam's copy can't be used: it starts only
with the Steam client running. The program is downloaded when you install the
game, so the MiSTer has to be online then. After that the game's sound is converted once, which takes
about an hour. To leave, open the OSD and choose Quit to Pinedra
Collection. gmcnaught's port: https://github.com/gmcnaught/celeste-mister

Chaos Field is hust's port of MileStone's arcade game, on the Pinedra SPEC VR2
core. It needs the arcade's GD-ROM as MAME's cfield set has it: `gdl-0025.chd`
and `cfield.zip`, both. Its program is downloaded when you install the game,
so the MiSTer has to be online then. Right after that the install prepares the
game's files, which takes about two minutes. A is the shot, B the sword and X
the field change; Select puts in a coin. F2 on a keyboard opens the arcade's
test menu. NAOMI BIOS on the game's Settings starts it through the arcade
board's own start screens; it needs the BIOS, which is in MAME's cfield.zip or
in naomi.zip. To leave, open the OSD and choose Quit to Pinedra Collection.
hust's port: https://archive.org/details/chaosfield-mister

Crazy Taxi is the arcade game and the Dreamcast game in one entry, on the
Pinedra SPEC VR2 core. The arcade game needs MAME's `crzytaxi.zip` and
`naomi.zip`, both. `naomi.zip` is copied and stays in the install folder, so
one file serves Chaos Field and Border Down too, whichever you install first.
The Dreamcast game needs the image of your own European disc, as a `.chd`, or
as a `.gdi` or a `.cue` with its track files, with Crazy Taxi in its name.
Either one is enough. With both installed, Version on the game's page chooses
which one starts. The programs are downloaded when you install the game, so
the MiSTer has to be online then. Right after that the install prepares the
game's files, which takes a minute or two. They run at full speed with the
Processor clock at 1000 MHz (Settings, General). To leave, open the OSD and
choose Quit to Pinedra Collection.

Crisp Games includes 24 games by ABA Games. No separate download is needed.
Choose a game with the D-pad or left stick and A. Follow its title screen for the actions on A and B.
Start pauses or resumes. Select returns to the list and exits from the list.
The 24 high scores are saved in `games/pinedra/crisp/scores.dat` by default.
Fan port by sukoshi1507 for Pinedra Collection.

Cursed Castilla is Maldita Castilla EX, Locomalito's and Abylight's extended
version of 2016, which is sold on Steam. It needs `data.win` from your own
copy, and of one build only: open Steam's console (`steam://open/console`),
enter `download_depot 534290 534291 8142126060031850682`, and copy the folder
Steam downloaded into the install folder or to the top of a USB drive. The
build Steam installs by itself does not work. The game's first start makes its
own file from `data.win`. The left stick or the D-pad moves, A attacks, B
jumps, and Start opens the game's menu. To leave, open the OSD and choose Quit
to Pinedra Collection.

Capcom vs. SNK Pro is gibletto's port, installed and started as his Marvel vs.
Capcom 2 and Capcom vs. SNK 2 are. It needs the arcade's GD-ROM as MAME's cvsgd
set has it, gdl-0004.chd and cvsgd.zip, or an image of your own Japanese
Dreamcast disc (T-1247M): a .gdi or .cue with its track files, whatever its
name, or a .chd or .iso with "Capcom vs. SNK" and "Pro" in its name. It plays
the first Capcom vs. SNK too: the arcade's, MAME's capsnk.zip, and your own
Japanese, USA or European disc (T-1217M, T-1218N, T-7017D), a .chd or .iso of
it named as dumps are ("Capcom vs. SNK (USA)"). Any one of the six is enough,
and Version on its page picks the one to start. Two .gdi images whose tracks
have the same names don't fit into its folder together, and the install then
leaves the second where it is: use a .chd for it. For Pro's Dreamcast version
in English, put the .xdelta file of Justin Gibbins's English translation patch
into the install folder or onto the USB drive too: the game applies it to your
disc's files at its next start, which takes a few seconds once. The rest of its
options (region, volume, custom colours, netplay) are in its OSD. gibletto's
port: https://github.com/gibletto/cvs-naomi-dc

Code Veronica X needs a US PlayStation 2 disc image (SLUS-20184): an `.iso` or
`.bin`, 1,883,996,160 bytes, with any file name, or a `.chd` with Veronica X in
its name. Other releases don't work. A `.chd` loads slower.
The program is downloaded during the install, so the MiSTer has to be online.
To leave, open the OSD and choose Quit to Pinedra Collection.
https://github.com/gibletto/recvx-decomp

Dark Forces uses the original PC game's DARK.GOB, SOUNDS.GOB, SPRITES.GOB,
TEXTURES.GOB and the complete LFD folder. Press Select for graphics and controls.

Daytona USA is the arcade game of 1994 and the Dreamcast game in one entry,
on the Pinedra SPEC VR2 core. The arcade game needs MAME's `daytona.zip`
(Revision A). The Dreamcast game needs the image of your own US disc
(MK-51037, version 1.004), a `.gdi` with its track files. Discs of other
regions are refused. Either one is enough. With both installed, Version on
the game's page chooses which one starts. The program is downloaded when you
install the game, so the MiSTer has to be online then. Save states, cheats
and Reset are in the OSD. It runs at full speed with the Processor clock at
1000 MHz (Settings, General). To leave, open the OSD and choose Quit to
Pinedra Collection.

Donut Dodo is Zapposh's arcade platformer. It needs `DonutDodo.pck` from your
own copy of Donut Dodo - RetroPie Edition, which is sold at
https://zapposh.itch.io/donut-dodo-retropie-edition. Unpack the download and
copy the file from its folder `DonutDodo/gamedata` into the install folder or
to the top of a USB drive: it is not found inside the zip. Only version 1.39
works, which this port was made for: the file has 32,821,568 bytes, and its
SHA-256 is `b5b9cc58ef3d767d70cc3290924b5b34ef58caa8ef033b617db6e4530ee2b78d`.
The file of another version, or of another edition such as Steam's, stays where
it is. The D-pad or the left stick moves, B jumps and confirms, A goes back and
X opens the options. Select or Start puts in a coin on the start screen and
pauses in a level. If your CRT hides the scores or a level's floor, set CRT
layout to On in the game's Settings: the score bar moves down and the picture
up. To leave, press Select and Start together, or open the OSD and choose Quit
to Pinedra Collection. gmcnaught's port:
https://github.com/gmcnaught/donut.dodo-mister

Doom's games take add-ons, map packs and mods. Put a `.wad` file (with a `.deh`
file of the same name if it comes with one), or a folder with one add-on's
files, into `addons` in Doom's games folder (`games/pinedra/doom/addons`), then
pick it in the game's settings under "Selected Add-on". Doom lists the add-ons
with maps for Doom, while Doom II, Plutonia and TNT list those with maps for
Doom II. Each add-on keeps its own saves. Installing from GOG's or Steam's DOOM
+ DOOM II also brings Sigil, Sigil II, No Rest for the Living and the Master
Levels. If you installed Doom before, put the setup file (or the game's folder)
into the install folder or at the top of a USB drive again: the game's settings
then show "Add-ons" with Install now. Classic, Boom and MBF map packs work,
mods made only for GZDoom don't.

Fatal Fury - Wild Ambition is Tourniquet's port of the arcade game, on the
Pinedra HyperNG64 core, which needs an SDRAM module. It needs MAME's fatfurwa
set and the board's BIOS set: fatfurwa.zip and hng64.zip, as MAME 0.289 has
them. The OSD has Service Mode. Aspect ratio, the analog video and the CRT
settings are in Pinedra Collection's Settings, Display. To leave, open the OSD
and choose Quit to Pinedra Collection.

Giga Wing 2 is Tourniquet's port of Takumi's arcade game, on the Pinedra SPEC
VR2 core. It needs MAME's `gwing2.zip` and no BIOS set. Its program is
downloaded when you install the game, so the MiSTer has to be online then, and
the install checks the ROM set in a few seconds. To leave, open the OSD and
choose Quit to Pinedra Collection. Tourniquet's port:
https://gitlab.com/DecompRecomp/gigawing2-recomp

Gradius IV is Tourniquet's port of Konami's arcade game, on the Pinedra Hornet
core, which needs an SDRAM module. It needs MAME's gradius4 set of the arcade
game: gradius4.zip. No BIOS set. If it says RTC checksum error at its first
start, choose Service Mode in the OSD, then go up to the last line and press
Start on each of the three pages that follow. The second asks: choose Yes. The
OSD has the game's own lines: Monitor Type, Skip Post and Invincibility.
Aspect ratio, the analog video and the CRT settings are in Pinedra
Collection's Settings, Display. To leave, open the OSD and choose Quit to
Pinedra Collection.

Gunroar is Kenta Cho's (ABA Games) free shooter of 2005, in sukoshi1507's fan
port. "Get the game" downloads its files from the port's release 0.1.2 (5 MB),
so the MiSTer has to be online for it. You need no files of your own. The
D-pad or the left stick moves, A or Y fires (held, the boat keeps its
direction), B or X is the lance, Start pauses, and Select then goes back to
the title. Down in the title picks the mode: Twin Stick fires with the right
stick, Double Play has a boat on each stick, Mouse needs a mouse. The scores
(gr.prf) and the last replay (replay/) are in `games/pinedra/gunroar/`. The
port: https://github.com/sukoshi1507/gunroar-pinedra

Homeworld needs three files from your own copy: `Homeworld.big`,
`HW_Comp.vce` and `HW_Music.wxd`. They are in the classic game's folder
`Homeworld1Classic/Data` of the Homeworld Remastered Collection (GOG or
Steam). An original CD version works too, in English and patched to 1.05:
from its folder copy `Update.big` as well, which holds the patch's data.
Add the `Movies` folder if you want the cutscenes.

Ikaruga is hust's port, which Pinedra Collection installs from hust's
archive.org item and starts through its own MiSTer main program (as Marvel vs.
Capcom 2, with its section in `MiSTer.ini`). It needs the arcade's GD-ROM as
MAME's ikaruga set has it: gdl-0010.chd and ikaruga.zip. Its first start
unpacks the GD-ROM, which takes under a minute. Until then its picture in
Pinedra Collection is the title screen from libretro-thumbnails, after that
one made from the game's own files. The Pinedra SPEC VR2 core draws for it.
Its options (Rotate and Flip for a screen that lies flat or a monitor on its
side, HDMI integer scale, NAOMI BIOS) are on its Settings in Pinedra
Collection, where a change counts from the next launch, and in its OSD, where
a change takes effect after Reset game. NAOMI BIOS starts the game as the
arcade board does, through the board's own start screens and with its system
menu; the BIOS is in MAME's ikaruga.zip or naomi.zip. If you installed Ikaruga
before it ran on this core, Pinedra Collection offers the update. hust's port:
https://archive.org/details/ikaruga-mister

KOF Neowave is Tourniquet's port of The King of Fighters Neowave, Sammy's and
SNK Playmore's arcade game for the Atomiswave, on the Pinedra SPEC VR2 core.
It needs MAME's `kofnw.zip` and no BIOS set, and installs as Giga Wing 2 does.
The Japanese version's set alone (`kofnwj.zip`) does not work. A is the light
kick, B the strong kick, X the light punch, Y the strong punch and R the fifth
button; Select puts in a coin. Tourniquet's port:
https://gitlab.com/DecompRecomp/kofnw-recomp

Lumines and Lumines II are Tourniquet's ports of Q Entertainment's PSP games.
Each needs the image of your own disc, as `.iso` or `.cso`, whatever its name:
the US releases of Lumines: Puzzle Fusion (ULUS10002) and of Lumines II
(ULUS10183). Other releases do not work and stay where they are. The programs
are downloaded when you install a game, so the MiSTer has to be online for it.
The OSD has a page, Unlocks, that gives all skins, stages and characters, and
another, Lock everything again, that takes them back. In Lumines II save with
Start in the game's main menu to keep them. To leave, open the OSD and choose
Quit to Pinedra Collection. https://gitlab.com/DecompRecomp/lumines-recomp

Maldita Castilla is Locomalito's freeware game of 2012, with music by
Gryzor87: "Get the game" downloads it (64 MB). The left stick or the D-pad
moves, A attacks, B jumps, and Start opens the game's menu. To leave, open the
OSD and choose Quit to Pinedra Collection. The game's site:
https://www.locomalito.com

MDK installs from GOG's setup file, `setup_mdk_1.0_hotfix_(56405).exe`, or
from the `TRAVERSE`, `FALL3D`, `STREAM` and `MISC` folders of the game
installed on a PC (GOG or Steam). GOG's setup file holds the game's texts in
several languages: the install window has a Language row for them, set to
English.

Marvel vs. Capcom 2 and Capcom vs. SNK 2 are gibletto's ports, which Pinedra
Collection downloads from his GitHub when you install a game's files: the
arcade's ROM set or GD-ROM, or an image of your own Dreamcast disc. They run
through his own MiSTer main program: the first time, Pinedra Collection asks
before it adds the game's section to `MiSTer.ini`, and keeps a copy of the
file beside it. Their music in the Music Player and their pictures in Pinedra
Collection come from the Dreamcast disc, as a .gdi, .cue or .iso image or its
files (not a .chd). With the arcade game alone there is no music, and the
picture is the game's title screen from libretro-thumbnails, downloaded once.
gibletto's ports: https://github.com/gibletto/mvc2-naomi-dc and
https://github.com/gibletto/cvs2-naomi-dc

While Pinedra Collection runs, it asks for new releases of the ports it
installs from their authors' GitHub with a MiSTer main program of their own
(Marvel vs. Capcom 2, Capcom vs. SNK 2, Touhou 6, Touhou 7 and Animal
Crossing). A newer one puts UPDATE on the game's picture and an Update button
beside Launch. Settings, General, Check for updates turns this off: nothing is
asked, no UPDATE shows and no title pictures are downloaded until you turn it
on again. New versions of Capcom vs. SNK Pro, Ikaruga and Under Defeat come
with an update of Pinedra instead.

MechWarrior 2 is Activision's game of 1995 (31st Century Combat), played by
BatMahn's MW2-Port and drawn by the Pinedra SPEC VR2 core with the look of the
game's PowerVR edition. It needs the image of your own DOS CD, a `.cue` with
its `.bin` files and with Mech and 2 in its name (`MECH2.CUE`), and two files
of the PowerVR edition: `MW2.PRJ` (47,688,466 bytes) and `skygnd.par`. Every
edition has an `MW2.PRJ`, and the DOS CD's own is not the one. Right after the
install the game's files are taken out of the image, which takes about three
minutes. The image stays, because the CD's music is played from it. The menus
need a mouse, and a keyboard for the pilot's name. In a mission Ctrl+Q goes
back to the menus. To leave, open the OSD and choose Quit to Pinedra
Collection. The engine: https://github.com/BatMahn/MW2-Port

NBA Play By Play is Tourniquet's port of Konami's arcade game, on the Pinedra
Hornet core, which needs an SDRAM module. It needs MAME's nbapbp set of the
arcade game: nbapbp.zip. No BIOS set. If it asks for the clock at its first
start, choose Service Mode in the OSD twice, then go up to Game mode in the
menu that follows and press Start. The OSD has the game's own lines: Monitor
Type and Skip Post. Aspect ratio, the analog video and the CRT settings are in
Pinedra Collection's Settings, Display. To leave, open the OSD and choose Quit
to Pinedra Collection.

Neverball is a free game of skill: tilt the floor to roll a ball through each
level to its goal, and collect enough coins on the way before the clock runs
out. It needs no files of yours: open its page in Pinedra Collection and choose
Install (118 MB). The left stick or the D-pad tilts the floor, the right stick
turns the camera, B confirms, A goes back and Start pauses. To leave, choose
Quit in the game's menu, or open the OSD and choose Quit to Pinedra Collection.
The game's site: https://neverball.org

Noiz2sa is Kenta Cho's (ABA Games) free shooter of 2002, in sukoshi1507's fan
port. "Get the game" downloads its files from the port's release 0.1.3 (13
MB), so the MiSTer has to be online for it. You need no files of your own. The
D-pad or the left stick moves, A or Y shoots and chooses, B or X slows the
ship down, and Start or Select pauses. Level 10 runs at 59 to 60
pictures a second with the processor at 800 MHz and at 1000 MHz. The
scores (noiz2sa.prf) are in `games/pinedra/noiz2sa/`. The port:
https://github.com/sukoshi1507/noiz2sa-pinedra

ROPES, INVORB, IMBALL and REFREV are included with One Button for All. Choose a game directly in Collection.
A starts, Start pauses and Select returns to the title. Press Select there to exit.

X-Wing needs a keyboard for pilot registration. Place GOG's 1998 Windows
setup file or the 1994 CD's `game.gog` directly in `pinedra/install/`.
For extracted files, X-Wing accepts one or more editions in year folders
in `pinedra/install/`. Use `1993/` for the DOS game with B-Wing, `1994/`
for the Collector's CD files or GOG's game.gog (89,526,528 bytes), and
`1998/` for the Windows game's IVFiles, X-Wing Data and XWINGCD folders.
Music in flight requires the 1993 or 1994 edition, even with the 1998 engine.
Keep copies of the originals. See the [file list and controls](../ports/openxw/README.md).
Select or F11 opens the settings panel.

OutRun 2006 Coast 2 Coast is ArkRetro's version for the Dreamcast, on the
Pinedra SPEC VR2 core. It needs the disc image that ArkRetro's converter
(https://www.patreon.com/posts/177994887) makes on a PC from your own European
PS2 disc (PAL, SLES-53998, version 1.02): `disc.gdi`, `track01.iso`,
`track02.raw` and `track03.iso`. Put the image of the PS2 disc (`.iso`, any
name) beside them to have the texts and voices in five languages, which the
game's Options choose, the disc's own music and films, and the scenery that
the converted disc lacks. The install then takes about three minutes more, and
the image stays on the card, because the game plays from it. Without it the
game is in the converted disc's language. The program is downloaded when you
install the game, so the MiSTer has to be online then. The right stick changes
the song during a race. It runs best with the Processor clock at 1000 MHz
(Settings, General). To leave, open the OSD and choose Quit to Pinedra
Collection, or press Start and Select together. Pads with motors vibrate, as
strong as the game's Options say (tested only with a DualSense by Bluetooth).

PARSEC47 is Kenta Cho's (ABA Games) free shooter of 2003, in sukoshi1507's fan
port. "Get the game" downloads its files from the port's release 0.1.2 (5 MB),
so the MiSTer has to be online for it. You need no files of your own. The D-pad
or the left stick moves and picks the difficulty, A or Y shoots, B or X slows
down for the special and picks the mode (Roll or Lock) in the title, Start
pauses, and Select then goes back to the title. In play it runs at 59 to 60
pictures a second at every size offered, with the processor at 800 MHz. Its
Resolution goes up to 1280 x 720. The scores (p47.prf) are in
`games/pinedra/parsec47/`. The port:
https://github.com/sukoshi1507/parsec47-pinedra

Choose each game directly in Collection. A starts, Start pauses and Select returns to the title.
Press Select again to exit. MAZTIC saves the latest unlocked level.

Pilotwings 64 is Turbochop's port of Nintendo's flight game. It needs an
unmodified dump of your own US cartridge, unpacked, as a `.z64`, `.v64` or
`.n64`. The European and Japanese versions don't work. Its program is
downloaded when you install the game, so the MiSTer has to be online then. The
left stick steers, the right stick looks around. Normal uses 640 x 480 with
MSAA. Enhanced offers 1024 x 768 at 4:3 or 1280 x 720 at 16:9. Both offer
30 or 60 fps. Controller selects MiSTer or N64 artwork for demos, help and
prompts. Analogue camera controls smooth camera movement and map zoom on
either preset. Both presets offer Bilinear and Three-point texture filtering.
Three-point needs core 1.7.0 or newer. Older cores keep Bilinear. In Enhanced,
select Show advanced to change resolution, detail distances, mipmaps or MSAA.
For more information, see Turbochop's port at
https://github.com/Turbochop/pilotwings64-pinedra

Power Stone 2 is kimchiman52's port of Capcom's Dreamcast game, on the Pinedra
SPEC VR2 core. It needs the image of your own USA disc (T-1211N, version 1.000)
as a `.gdi` or `.cue` with its track files, or a `.chd`; other releases don't
work, and the install leaves them where they are. Its program is downloaded
when you install the game, so the MiSTer has to be online then. Right after
that the install takes the game's files out of the image, in a minute or two.
Pads work as Dreamcast pads; set the buttons once in the OSD. To leave, open
the OSD and choose Quit to Pinedra Collection. kimchiman52's port:
https://github.com/kimchiman52/powerstone2-mister

Plants vs. Zombies needs `main.pak` from your own copy of the Game of the Year
Edition, for example Steam's: copy the file from the installed game's folder
into the install folder or to the top of a USB drive. The game's first edition
does not work. The left stick or the D-pad moves the cursor, from square to
square on the lawn. B clicks and plants, A takes the shovel, L and R choose a
seed packet, and Y hits with the hammer and pulls the slot machine's lever.
Start opens the menu and Select pauses. A mouse works too. The game loads for
some 20 seconds. The level is saved when you leave through the OSD's Quit to
Pinedra Collection, and the game offers to continue it. 640 x 480 is the
smallest size its texts can be read at. PvZ-Portable:
https://github.com/wszqkzqk/PvZ-Portable, the fork:
https://github.com/nullptr97j/PvZ-PortMaster

The Quake II demo comes with Pinedra: "Get the demo" on Quake II's page
installs it, and it plays the demo's three levels until you add the full game
(with update_all it's there right away).

Roads Edge is Tourniquet's port of the arcade game, on the Pinedra HyperNG64
core, which needs an SDRAM module. It needs MAME's roadedge set and the
board's BIOS set: roadedge.zip and hng64.zip, as MAME 0.289 has them. The OSD
has Service Mode. Aspect ratio, the analog video and the CRT settings are in
Pinedra Collection's Settings, Display. To leave, open the OSD and choose Quit
to Pinedra Collection.

rRootage is Kenta Cho's (ABA Games) free shooter of 2003, in sukoshi1507's fan
port. "Get the game" downloads its files from the port's release 0.1.4 (4 MB),
so the MiSTer has to be online for it. You need no files of your own. The
D-pad or the left stick moves, A or Y fires the laser, B or X is the special
of the mode you picked, and Start or Select pauses. In the menu, B or X picks
the mode. The ship slows down while the laser fires. The scores are in
`games/pinedra/rrootage/rr.prf`. The port:
https://github.com/sukoshi1507/rrootage-pinedra

Samurai Shodown 64 is Tourniquet's port of the arcade game, on the Pinedra
HyperNG64 core, which needs an SDRAM module. It needs MAME's sams64 set and
the board's BIOS set: sams64.zip and hng64.zip, as MAME 0.289 has them. The
OSD has Service Mode. Aspect ratio, the analog video and the CRT settings are
in Pinedra Collection's Settings, Display. To leave, open the OSD and choose
Quit to Pinedra Collection.

Samurai Shodown 64 - Warriors Rage is Tourniquet's port of the arcade game, on
the Pinedra HyperNG64 core, which needs an SDRAM module. It needs MAME's
sams64_2 set and the board's BIOS set: sams64_2.zip and hng64.zip, as MAME
0.289 has them. The OSD has Service Mode. Aspect ratio, the analog video and
the CRT settings are in Pinedra Collection's Settings, Display. To leave, open
the OSD and choose Quit to Pinedra Collection.

Sunstreak is sukoshi1507's own arcade racer of 2026, free, in two editions
under one entry. The Resolution in its Settings picks one: 640 x 480 is the
4:3 picture, drawn at 320 x 200 pixels, and 640 x 360 the 16:9 one. "Get the
game" downloads both editions' files from the port's release 1.0.1 (14 MB),
so the MiSTer has to be online for it. You need no files of your own, and
other versions' files don't work. Both editions share their scores, records
and ghosts. The left stick or the D-pad steers, A or R is the gas, B, X or L
the brake, Start pauses and Select goes back. The port:
https://github.com/sukoshi1507/sunstreak-pinedra

Super Geometry Dust is Turbochop's port, and "Get the game" installs it.
**Move** in the game's Settings takes the high scores and in-game settings
with the game. **Delete** removes them too. To keep them, use the
[standalone uninstall script](https://github.com/Turbochop/super-geometry-dust-pinedra/releases/latest/download/uninstall_super_geometry_dust.sh)
from the port's release instead.

Teraburst is Tourniquet's port of Konami's arcade game, on the Pinedra Hornet
core, which needs an SDRAM module. It needs MAME's terabrst set of the arcade
game: terabrst.zip. No BIOS set. If it says RTC data error at its first start,
choose Service Mode in the OSD once. The OSD has the game's own lines: Monitor
Type, what aims, and a white border for a Sinden light gun. The D-pad, the
left stick or a mouse aims. Light guns are untested. Aspect ratio, the analog
video and the CRT settings are in Pinedra Collection's Settings, Display. To
leave, open the OSD and choose Quit to Pinedra Collection.

Touhou 6, Touhou 7 and Animal Crossing are kimchiman52's ports, which Pinedra
Collection installs from their GitHub and starts through their own MiSTer main
programs (as Marvel vs. Capcom 2, with their sections in `MiSTer.ini`). Touhou
6 needs the files of your own copy of the game at version 1.02h: its six .DAT
files and its bgm folder (the Steam edition's files do not work). Touhou 7
needs version 1.00b's th07.dat and thbgm.dat. Animal Crossing needs the image
of your own USA disc (GAFE01, revision 0) as a .iso or .gcm. Their options are
in their OSD. kimchiman52's ports: https://github.com/kimchiman52/th06-mister,
https://github.com/kimchiman52/th07-mister and
https://github.com/kimchiman52/animal-crossing-mister

Thrill Drive is Tourniquet's port of Konami's arcade game, on the Pinedra
Hornet core, which needs an SDRAM module. It needs MAME's thrilldgeu set of
the arcade game: thrilld.zip as a merged set has it, or thrilldgeu.zip. A
split set needs both. No BIOS set. If it says backup data error at its first
start, choose Service Mode in the OSD, then go down to Save and exit and press
Start. The OSD has the game's own lines: Monitor Type, HDMI deinterlace and
Skip Post. Aspect ratio, the analog video and the CRT settings are in Pinedra
Collection's Settings, Display. To leave, open the OSD and choose Quit to
Pinedra Collection.

Titanion is a free PC game by Kenta Cho (ABA Games). Get the game downloads
`titanion-data-f286b876-v1.zip` from GitHub. No other files are needed.
For manual setup, copy the contents of its data folder to `games/pinedra/titanion/`.
Choose Classic, Basic or Modern with Up or Down. A or Y starts and fires. B or X captures enemies or provokes them. The title plays the last run automatically.
Move with the D-pad or left stick. Start pauses or resumes. Select while paused returns to the title.
The game saves `ttn.prf` and `replay/last.rpl` in the same folder.
Fan port by sukoshi1507 for Pinedra Collection.

Torus Trooper is Kenta Cho's (ABA Games) free shooter of 2004, in sukoshi1507's
fan port. "Get the game" downloads its files from the port's release 0.1.2 (6
MB), so the MiSTer has to be online for it. You need no files of your own. The
D-pad or the left stick steers and picks the grade and level, Up speeds up, A
or Y shoots, B or X is the charge shot (hold it, let go), Start pauses, and
Select then goes back to the title. In play with the processor at 800 MHz it
runs at 56 to 60 pictures a second on average at every size offered. The course
is made at random: one busy run averaged 46, and in the busiest parts it can
fall below 40 for a moment; the game keeps its pace. Its Resolution goes up to
1280 x 720. The scores (tt.prf) and the last replay (replay/) are in
`games/pinedra/torustrooper/`. The port:
https://github.com/sukoshi1507/torustrooper-pinedra

TUMIKI Fighters is Kenta Cho's (ABA Games) free shooter of 2004, in
sukoshi1507's fan port. "Get the game" downloads its files from the port's
release 0.1.2 (5 MB), so the MiSTer has to be online for it. You need no files
of your own. The D-pad or the left stick moves, A or Y shoots, B or X slows
down and pulls the caught pieces in, Start pauses, and Select then goes back to
the title. In play it runs at 60 pictures a second at every size up to 1440 x
1080 and at 56 at 1920 x 1080, with the processor at 800 MHz. The scores
(tf.prf) are in `games/pinedra/tumiki/`. The port:
https://github.com/sukoshi1507/tumiki-pinedra

Tyrian 2.1 is freeware: "Get the game" downloads it. Tyrian 2000 (GOG) works
as well: put its folder into the install folder or at the top of a USB drive
and use "Install game files".

Under Defeat is hust's port too, installed and started as Ikaruga is. It needs
the arcade's GD-ROM as MAME's undefeat set has it: gdl-0035.chd and
undefeat.zip. Its first start unpacks the GD-ROM, which takes a minute or two.
The Pinedra SPEC VR2 core draws for it too, and it has the NAOMI BIOS option
as Ikaruga has. Its other options are in its OSD. hust's port:
https://archive.org/details/underdefeat-mister

Undertale is Toby Fox's role-playing game of 2015, which is sold on Steam and
GOG. It needs the files of your own installed copy, the Windows or the Linux
version: copy the game's folder (`data.win` and the `.ogg` files beside it; the
Linux version's `assets` folder) into the install folder or to the top of a USB
drive. The game's first start packs the music, which takes some 20 seconds. The
left stick or the D-pad moves, the lower button confirms, the right one
cancels, the upper or left one opens the game's menu, and Start confirms too.
For a 15 kHz CRT the game's settings have 15 kHz lines, "240p and 480i": steady
240 lines, and all 480 in battles. To leave, open the OSD and choose Quit to
Pinedra Collection.

Virtua Fighter 4 - Final Tuned (Pinedra Edition): Sega's 2004 fighting game for
the NAOMI 2 board, the last version of Virtua Fighter 4. Originally decompiled
by djanice1980
(https://github.com/djanice1980/VF4-Final-Tuned-Rev-B-Decomp-Source). Optimised
for the DE10-Nano and the Pinedra SPEC VR2 core. This was achieved by carefully
reducing the detail of the character models, scenes, lighting and deformation
(snow, sand) to fit a strict polygon budget. Fights are drawn at up to 60 frames
a second; Refresh rate on the OSD has a 30fps mode. See
https://gitlab.com/DecompRecomp/vf4ft-recomp. The install process will take a
few minutes. It needs the Processor clock at 1000 MHz (Settings, General).

Virtual-On Oratorio Tangram is the arcade game (version 5.66) and the
Dreamcast game in one entry, on the Pinedra SPEC VR2 core. The arcade game
needs MAME's `vonot.zip` and `naomi.zip`, both. `naomi.zip` is copied and
stays in the install folder for other games. The Dreamcast game needs the
image of your own US disc (T13004N, version 1.000), a `.gdi` with its track
files. Discs of other regions are refused. Either one is enough. With both
installed, Version on the game's page chooses which one starts. The program
is downloaded when you install the game, so the MiSTer has to be online
then. Save states, cheats and Reset are in the OSD. It runs at full speed
with the Processor clock at 1000 MHz (Settings, General). To leave, open
the OSD and choose Quit to Pinedra Collection.

Virtua Tennis 2 is Tourniquet's port of Sega's arcade game, on the Pinedra
SPEC VR2 core. It needs the arcade's GD-ROM as MAME's vtennis2 set has it:
`gds-0015a.chd` and `vtennis2.zip`, both, and no BIOS set. Its program is
downloaded when you install the game, so the MiSTer has to be online then.
Right after that the install makes the game's file from the disc image. A
match needs the Processor clock at 1000 MHz (Settings, General) for 60 frames
a second. To leave, open the OSD and choose Quit to Pinedra Collection.
Tourniquet's port: https://gitlab.com/DecompRecomp/vtennis2-recomp

Xtreme Rally is Tourniquet's port of the arcade game, on the Pinedra HyperNG64
core, which needs an SDRAM module. It needs MAME's xrally set and the board's
BIOS set: xrally.zip and hng64.zip, as MAME 0.289 has them. The OSD has
Service Mode. Aspect ratio, the analog video and the CRT settings are in
Pinedra Collection's Settings, Display. To leave, open the OSD and choose Quit
to Pinedra Collection.

Zero Gunner 2 is Tourniquet's port of Psikyo's arcade game, on the Pinedra
SPEC VR2 core. It needs MAME's `zerogu2.zip` and no BIOS set, and installs as
Giga Wing 2 does. Tourniquet's port:
https://gitlab.com/DecompRecomp/zerogunner2-recomp

Z-LOCK is a free PC game by Jumpei Isshiki (HELLO WORLD PROJECT). Get the game downloads
`zlock-data-2b0cac32-v1.zip` from GitHub. No other files are needed.
For manual setup, copy the contents of its data folder to `games/pinedra/zlock/`.
Let enemies lock on to power up your shots. A or Y confirms and fires. B or X triggers the special attack. At the title B or X plays the last run.
Move with the D-pad or left stick. Start pauses or resumes. Select while paused returns to the title.
The game saves `score.dat`, `config.dat` and `last.rep` in the same folder.
Fan port by sukoshi1507 for Pinedra Collection.
<!-- /titles -->

## Playing

Pick a game in the "Pinedra Collection" menu folder. Its core loads, Pinedra's logo
plays for a few seconds (any key or button skips it), then the game starts.
Quitting from the game's own menu takes you back to MiSTer's menu, and so
does loading another core from the OSD. In a game's OSD (F12 or the menu
button), "Quit to Pinedra Collection" ends the game and opens Pinedra
Collection: whatever you haven't saved in the game is lost.

Pinedra Collection works with the keyboard (arrows, Enter, Esc, Q and E for the
pages, P to play) or a controller (d-pad or left stick, A, B, the shoulder
buttons, Start). The button hints follow whichever you used last. A on a
setting opens a list of its values.

Per game, Pinedra Collection sets the resolution, vertical sync, the FPS counter
(Show FPS) and, on a FreeSync TV over HDMI, the frame rate: Frame rate locks
the output to a fixed 25 to 100 fps, offering only the rates your TV
supports. A resolution picked in the game's own menu shows up in Pinedra Collection as
well. Show FPS overrides the game's own menu on every launch. The shooters have
Invert look: pushing the right stick up looks down, as some players prefer. The
mouse isn't affected. In Doom, Heretic and Hexen the stick looks up and down only
with mouse look (free look) on in the game's menu.

Pinedra Collection's Settings, Music Player plays the music of your installed games
from their own files, as the games play it: pick a game, then a track, and the
game's next tracks follow. It keeps playing while you browse Pinedra Collection
and stops when a game starts. Start stops it. Right from a game's tracks goes to
the Visualizer button: the music's pictures, full screen (left and right change
them, B goes back). The tracks go by their titles on the game's soundtrack where
they have one, and by where they play in the game where they have none. Each game
and track shows its music's format: OGG, MP3, WAV, MIDI, ADX, OPL (the FM
synthesizer Heretic, Hexen and Tyrian play their music on), ORG (Cave Story's own
songs, played with the game's instruments), WXD (Homeworld's own music file: it
needs Homeworld 0.1.2 or later) or AICA (the arcade's sound chip, for Ikaruga's
music: it needs Ikaruga 0.2.2 or later). Ikaruga, Under Defeat and Cave Story
unpack their files at the game's first start, so start the game once to see its
music here. Crazy Taxi's music is the Dreamcast version's. Donut Dodo and Cash
Cow DX list their levels' music, without the jingles.

Some games keep their music in a form the Music Player cannot read:

<!-- titles: names no_music -->
Animal Crossing, AREA2048, Beast Busters - Second Nightmare, Buriki One, the
arcade version of Crazy Taxi, Fatal Fury - Wild Ambition, Giga Wing 2,
Gradius IV, KOF Neowave, Lumines, Lumines II, NBA Play By Play, OutRun 2006
Coast 2 Coast, Pilotwings 64, Plants vs. Zombies, Roads Edge, Samurai
Shodown 64, Samurai Shodown 64 - Warriors Rage, Teraburst, Thrill Drive,
Virtua Fighter 4 FT, Virtua Tennis 2, Xtreme Rally, Zero Gunner 2 and
Z-LOCK.
<!-- /titles -->

Pinedra Collection's Settings, General, Processor clock sets how fast the
MiSTer's processor runs while Pinedra's games run: 800 MHz as it comes, 1000
MHz, which most boards run and the more demanding titles coming soon will
need, or 1200 MHz for boards that won the silicon lottery and have good
cooling (a heatsink with a fan). A higher clock is tested for half a minute
before it's kept. If your MiSTer freezes during the test, turn it off and on
again, and Pinedra Collection goes back to the clock that worked. The clock
goes back to 800 MHz when the game ends, and other cores aren't affected.
Pinedra Collection asks about it once, at its first start after the update.

Settings, General, GPU clock sets how fast Pinedra's GPU runs in games: 125
MHz, about 20% faster, or 100 MHz, the clock the GPU was designed for. Some
MiSTers can't keep up with 125 MHz: choose 100 MHz if a game freezes or shows
wrong pixels. The new clock takes effect from the next start of a game.
Pinedra Collection itself always runs at 100 MHz, so its settings are always
within reach. The first game on 125 MHz is a test: if its picture stops in
the first half minute, Pinedra sets 100 MHz and goes back to Pinedra
Collection by itself, and if your MiSTer froze completely, switching it off
and on again does the same. The start animation shows the clock of the core
that runs, in its corner under the core's name and version: ogl is Pinedra
GPU's first core and es2 is Pinedra ES2.

The games of the Pinedra SPEC VR2 core, such as Crazy Taxi, have a clock of
their own, once such a game is installed: Settings, General, GPU clock (SPEC
VR2). 133 MHz is the clock that core is made to run at. Choose 120, 109 or
100 MHz if a game freezes or shows wrong pixels. It takes effect from the
next start of a game. No test runs for this clock.

Settings, General, Performance overlay shows the frame rate and where each
frame's time goes (processor, driver, GPU) in the top right corner of every
game: Compact, or Detailed with each processor core's load, the clock, the
free memory and the busiest other programs. Alt + Print Screen switches it in
a game, through compact, detailed and off.

Settings, Themes changes Pinedra Collection's look. Go up and down the list
and the theme changes at once.

While one of Pinedra's games runs, the other programs in the background get the
processor only when the game doesn't need it, so they can't make it stutter.
They keep working, just more slowly (Settings, CPU Activity, Other programs).

Five programs of other projects keep working during games and can make them
stutter: the hybrid ports' launcher, MiSTer Frontier, Zaparoo, MisterZine and
Remote (mrext). Each one has a switch in Settings, CPU Activity. Paused, it waits
while one of Pinedra's games runs and carries on when you leave the game. All
but Zaparoo are paused during games by default. Zaparoo keeps running so that
you can switch games with a card, at the lowest priority like the other
programs. Set it to Paused during games if you don't need that. Its cards then
do nothing in Pinedra's games. While Remote is paused, your phone can't control
the MiSTer until you leave the game.

The Processes button there shows the other programs that used the processor in
the last 30 seconds, like top does: how much of a processor core each one took, how
often a second it woke up, and what happens to it in games. Each wake-up takes
the core from a game for a moment. Programs marked in yellow take 1 % or more,
or wake up 10 times a second or more.

Quake III Arena and Team Arena download missing maps and mods when you join
a server (Pinedra Collection's Auto download, on by default, which also overrides the
game's own menu on every launch).

Keyboard, mouse and player 1's controller go to the game. The analog
output's signal (Auto, 31 kHz or 15 kHz), the 15 kHz lines (interlaced or
progressive), the 15 kHz refresh (60 or 50 Hz) and which screen vertical sync
follows are set once for every game, in Pinedra Collection's Settings, Display.
Changing the signal asks whether your screen shows it and switches back by
itself after 12 seconds if you don't confirm. The OSD (F12 or the menu
button) still has MiSTer's own settings for each game, such as the scaler
and the volume.

Some games name their buttons in MiSTer's button dialog (OSD, Define
buttons): Cave Story asks for "Fire" and "Jump" in place of A and B. The
buttons are where they were, and a controller you set up before works as
before. MiSTer treats these games' menu entries like an arcade core's. If
your MiSTer.ini has a section `[arcade]`, Pinedra Collection asks once
whether it may add a few lines at the end of MiSTer.ini, so that these
games keep the settings they have now. It shows the lines first. You can
also do this later in Settings, General, Arcade settings.

Quake II controls: WASD and mouse (space jumps, C crouches, the wheel
switches weapons), or the arrows like the original. On a controller the left
stick moves and the right stick looks, A jumps, B crouches, X and Y switch
weapons, R and the right trigger fire, L and the left trigger walk, Select
opens the inventory and Start the menu. MiSTer sets these buttons up by
itself. Everything can be remapped in the game's own options.

Quake controls: on a controller like Quake II (B swims down, Select shows the
scores). On the keyboard like id's original: arrows move and turn, Ctrl or
the left mouse button fires, space jumps, 1 to 8 pick a weapon, Shift walks,
the mouse looks while you hold its middle button. Everything can be remapped
in the game's own options.

Quake III Arena controls: on a controller like Quake II (Select shows the
scores, the d-pad moves and turns, and in the menus the d-pad or left stick
moves, A selects, B or Start goes back). Keyboard and mouse like id's
original, WASD and mouse. In the console, commands need a leading `/` while a
match is running (without it the line goes to chat).

Duke Nukem 3D controls: on a controller the left stick moves and the right
stick looks, A jumps, B crouches, X and Y switch weapons, R and the right
trigger fire, L opens doors and uses things, the left trigger kicks, Select
uses the inventory item (the stick buttons choose it) and Start opens the
menu. Keyboard and mouse as in EDuke32, everything can be remapped in the
game's own options.

Cave Story controls: on a controller the d-pad or the left stick moves and
looks up and down, B jumps, A fires, L and R switch weapons, Y opens the
inventory, X the map and Start the menu. On the keyboard the game's own
keys: the arrows, Z jumps, X fires, A and S switch weapons, Q the
inventory, W the map.

Tyrian controls: on a controller the d-pad or the left stick moves and goes
through the menus, A fires, B changes the rear weapon's mode, X or L fires the
left sidekick, Y or R the right one, Start opens the game's menu and Select
pauses. On the keyboard the game's own keys, which its setup menu shows and
changes. The game gives the ship inertia: it speeds up over a few frames and
drifts on after you let go, as in 1995. On Tyrian's Settings in Pinedra
Collection, Ship inertia Off makes it move at full speed at once and stop the
moment you let go.

Marvel vs. Capcom 2, Capcom vs. SNK 2 and Capcom vs. SNK Pro controls: set
the buttons once in the OSD (System, Define joystick buttons), as for any core: it asks for the
game's own buttons in the game's order. A pad not set up yet plays as the
cabinet, Y X L over B A R, Select inserts a coin. Hold Start and Coin for two
seconds to quit. Test opens the arcade's own test menu once you have set a
button for it.

## Screens

Games start at 640 × 480, which a 15 kHz CRT shows in full, and so does any
HDMI display. Every game's Resolution menu also offers 640 × 240 (240p): the
game drawn in 240 lines, which a 15 kHz CRT shows without interlace, so
without flicker and a little faster, at half the vertical detail (small text
gets hard to read). CRTs hide the edges of the picture (overscan), and the HUD
with them: Pinedra Collection's Settings, Display, "CRT visible area" shrinks every game
at 640 × 480 (and Pinedra Collection) into the middle of the screen with a black border.
Higher resolutions (HDMI) aren't affected. Pick the largest value where
Pinedra Collection's yellow frame shows on all four sides (with Pinedra Collection's Screen at
640 × 480). If your CRT shows the picture off-center, the same page shifts
it left, right, up and down for every game, like a TV's own position
controls (HDMI isn't affected). The games of the Pinedra SPEC VR2 core, such
as Crazy Taxi, fill the whole picture, and the visible area doesn't reach
them. For them the same page has "CRT picture width (SPEC VR2)", once such a
game is installed: it loads that core with a test picture, where left and
right make the picture narrower or wider, A keeps the width and B leaves it
as it was. The height stays as it is. Higher resolutions (800 × 600 up to
1920 × 1080) are for HDMI and VGA monitors: set them in Pinedra Collection or in the
game. Pinedra Collection shows each resolution's aspect ratio (4:3, 16:9, 5:4).
Pinedra Collection's own Screen setting is Auto: 1280 × 720 when a display is on HDMI
(and `MiSTer.ini` has no `direct_video`), otherwise 640 × 480. You can also
set 640 × 480, 960 × 540, 1024 × 768 or 1280 × 720.

On HDMI the MiSTer scales every picture to its single output mode.
Resolutions that aren't a whole multiple of it, such as 1024 × 768 on a
1080p display, look smoother with a scaler filter than with plain scaling.
The core's OSD (video processing) takes MiSTer's filter files, as for any
MiSTer core: a horizontal filter, a vertical one (a scanline filter there
gives the lines of a CRT) and a shadow mask. MiSTer keeps them for each
game. The output mode is the `video_mode` line in `MiSTer.ini`
(MiSTer's default is 720p; Pinedra doesn't change it). Some resolutions fit
it exactly and stay sharp without a filter:

| Output | 16:9 | 4:3 (black bars at the sides) |
|---|---|---|
| 1080p | 640 × 360, 960 × 540, 1920 × 1080 | 480 × 360, 720 × 540, 1440 × 1080 |
| 720p | 640 × 360, 1280 × 720 | 480 × 360, 960 × 720 |

480 × 360 and 640 × 360 take the GPU less work than 640 × 480, 720 × 540 a
little more; 960 × 720, 1280 × 720 and up are for lighter games. With `vscale_mode=4` or `5` (integer scaling) in `MiSTer.ini`,
the MiSTer switches its HDMI output to a whole multiple of the game's
resolution, so 960 × 540 can go out as 540p, which many TVs can't display
(black screen): pick 640 × 360, or another `vscale_mode`. Pinedra Collection
warns at launch when a game's resolution would go out that way: Back, or
Proceed to start anyway. "Don't show this again" turns the warning off, and
Settings, General, "Size warning" turns it back on.

Is your screen turned on its side, as in an arcade cabinet for vertical
games? Pinedra Collection draws itself upright on it: Settings, Display,
"Screen orientation". CW is for a screen turned clockwise, CCW for one
turned counter-clockwise. Auto, which is the default, follows `osd_rotate`
in `MiSTer.ini`, the setting that turns MiSTer's own menu: 1 is CW and 2 is
CCW. The resolutions stay the same, 640 × 480 on a 15 kHz CRT included, and
the CRT picture's position on the same page then moves the picture the way
you see it. Games are not turned, so this is for a cabinet with games made
for such a screen.

MiSTer's OSD is turned with `osd_rotate` too, so it stands upright on such
a screen: in Pinedra Collection and in the games drawn by Pinedra GPU's
first core. In the games of the Pinedra ES2 and Pinedra SPEC VR2 cores the
OSD is not turned yet.

## When something goes wrong

- A Pinedra core stays black: Pinedra's daemon probably isn't running. Run
  `pinedra_setup` from the Scripts menu. Once is enough, from then on it
  starts with the MiSTer. It also repairs `linux/user-startup.sh` when the
  daemon couldn't start from it, for example after the file was saved on
  Windows.
- Pinedra's folder is on a network drive (a NAS): the drive is mounted some
  time after the MiSTer starts, so the daemon waits for it, up to ten minutes.
  A Pinedra core you load before the drive is there stays black until it is,
  then it starts by itself. If the cores are still black after a restart, run
  `pinedra_setup` once.
- A Pinedra core still stays black, even after loading it again: power the
  MiSTer off and on once. A restart while a game was rendering can leave the
  FPGA's memory connection in a state only a power cycle clears (the reset
  button no longer causes this).
- A game that quits on its own shows an error screen: what happened and the
  last lines of the log. "Save a bug report" writes one text file to the
  card, `pinedra/bugreports/bugreport-DATE-TIME.txt`, with the log, the
  versions, the settings and `MiSTer.ini`. Please send it along with a few
  words on what you were doing, via https://www.patreon.com/pinedragpu.
- Pinedra Collection's System page can save a bug report too.
- A game stutters every few seconds: look at Settings, CPU Activity, Processes
  for a program marked in yellow. The bug report lists them too.
- Your network needs a proxy for downloads: put the line
  `http_proxy = http://192.168.1.5:7890` (with your proxy's address) into the
  `[MiSTer]` section of `downloader.ini` in the card's top folder. Pinedra
  uses the same setting as update_all. It also takes `http_proxy` and
  `https_proxy` from `/etc/environment` or `/etc/profile`, but a Linux update
  of the MiSTer can remove those. A change works from the next start of
  Pinedra Collection.
- Running update_all (or the offline installer) again repairs an
  installation. Your settings, saves and game files stay.

## Updating

update_all fetches every new version, nothing else to do. With the offline
package: install the new package the same way. Settings, saves and game
files stay. Files from the previous version that the new one no longer has
get removed.

Pinedra Collection also tells you when a new release is out. When it starts
it looks at the update database, and if there is a newer release than yours
a notice says so and shows what the release brings. **Update now** downloads
the new files and starts Pinedra Collection again. **Later** closes the
notice, which comes once for each release. After that an exclamation mark
at the Settings tab reminds you, and Settings, Update has the same button.
This updates Pinedra the way update_all does, and nothing else on the
MiSTer, so you can use either. With Settings, General, Check for updates
off, Pinedra Collection does not look and shows no notice.

A MiSTer set up with the offline package gets the notice too when it is
online. There **Update now** also adds Pinedra to update_all: it puts
`downloader_pinedra_gpu.ini` into the card's top folder, so later updates
come the same way, and update_all keeps Pinedra up to date as well if you
run it. **Later** leaves the MiSTer as it is, and the next offline package
installs as before.

Some games get their program from their own project (Crazy Taxi and Giga
Wing 2, for example). After an update, Pinedra Collection downloads their
new programs in the background while it runs. A line at the bottom shows the
progress, and you can keep using everything else. A game that is being
updated says UPDATING and starts as soon as its program is there. With
Settings, General, Check for updates off, nothing is downloaded and these
games start with the programs they have.

## Removing

Installed with update_all: over SSH, run `/media/fat/Scripts/pinedra_setup.sh
--off` (stops the daemon, takes it out of `linux/user-startup.sh` and removes
the "Pinedra Collection" menu folder), then `/media/fat/Scripts/update.sh
--uninstall pinedra_gpu`: Downloader removes Pinedra's files, the setup
script and `downloader_pinedra_gpu.ini`.

From the offline package: over SSH,
`/media/fat/Scripts/pinedra_install.sh --uninstall`. It removes Pinedra's
files, the engine data, the cores and the line in `linux/user-startup.sh`.

Both leave your game files and saves (`games/pinedra`, or wherever you moved
a game) and Pinedra's settings (`pinedra/settings`) on the card: delete those
folders to remove them too.

## Licences

Pinedra's own parts are open source: the core under the GPL 3 and the driver
under the LGPL 3 (https://github.com/catallo/pinedra-gpu), Pinedra Collection
and its scripts under the MPL 2.0
(https://github.com/pinedra-collection/collection). Each game
runs on a source port under its own
licence, as do the libraries (SDL2, OpenAL Soft and others). Their texts are
in `pinedra/licenses`. The source code of every port and library as built
for this release, with Pinedra's changes, is available next to the release:
`pinedra-gpu-VERSION-sources.tar.gz` on each release's page at
https://github.com/pinedra-collection/collection/releases (and at https://pinedra.ai/releases/VERSION/).
The Quake II demo data is id Software's, under its own licence
(`pinedra/q2/q2demo/license.txt`): it may be copied free of charge, with that
licence next to it. The instruments the games play their MIDI music with are
EAWPats by Eric A. Welsh (`pinedra/timidity/eawpats/copyrigh.txt`), which
your MiSTer downloads from Gentoo's mirrors the first time you play a game
with MIDI music from Pinedra Collection, or a MIDI tune in its Music Player;
until then, and wherever the download fails, FreePats plays
(`pinedra/licenses`).
