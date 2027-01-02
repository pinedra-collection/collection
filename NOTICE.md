# Third-party notices

Pinedra Collection's own code in this repository is under the Mozilla Public License 2.0 (`LICENSE`).
This file lists what comes from elsewhere. The licence texts travel with the builds: each recipe copies
its upstream's licence next to the program, and every Pinedra Collection release carries them in
`/media/fat/pinedra/licenses/` together with a sources tarball of everything it was built from.

## The engines (built by the recipes in `ports/`)

Each recipe clones the upstream project at the commit or tag it pins and applies the patches in its
folder. The patches are changes to those projects and are under the same licence as the project.

<!-- titles: notice_engine -->
| Title | Engine | Upstream | Licence |
|---|---|---|---|
| A7Xpg | Kenta Cho's A7Xpg, M-HT's D 2 and SDL2 version with sukoshi1507's patch | github.com/M-HT/a7xpg | BSD 2-Clause (game and patch). See `ports/a7xpg/LICENSES-libraries.txt` for dependencies. |
| Abuse | Abuse 1.0.9 | github.com/metinc/abuse | Mixed per upstream COPYING, including GPL 2 or later, WTFPL and public domain code. toml11 under MIT. |
| AREA2048 | Jumpei Isshiki's AREA2048, M-HT's D 2 and SDL2 version with sukoshi1507's patch | github.com/M-HT/area2048 | BSD 2-Clause (game and patch). See `ports/area2048/LICENSES-libraries.txt` for dependencies. |
| Cash Cow DX | Godot 4.3 with gmcnaught's port | github.com/godotengine/godot, github.com/gmcnaught/cash.cow.dx-mister | MIT (Godot, and the port's code here: `ports/cashcowdx/LICENSE`); GPL 3 (the port's script patches, which `build.sh` downloads) |
| Cave Story | NXEngine-evo | github.com/nxengine/nxengine-evo | GPL 3 |
| Crisp Games | ABA Games' crisp-game-lib-portable and eight additional crisp-game-lib-games adaptations with sukoshi1507's SDL2 port | github.com/abagames/crisp-game-lib-portable | MIT. See `ports/crisp/LICENSE.txt` and `ports/crisp/LICENSE-games.txt`. |
| Cursed Castilla's data patch | xdelta 3.0.11, and PortMaster's patch.xdelta | github.com/jmacd/xdelta, github.com/PortsMaster/PortMaster-New | xdelta: GPL 2, its liblzma: public domain. The patch as PortMaster distributes it |
| Dark Forces | The Force Engine with the MiSTer port | github.com/asturur/TheForceEngine (pinedra-mister) | GPL 2. Droid Sans, Droid Sans Mono and Open Sans fonts under Apache 2.0. Noto Sans under SIL OFL 1.1. |
| Donut Dodo | Godot 3.5.2 with FRT 2.1.0 | github.com/godotengine/godot, github.com/efornara/frt | MIT |
| Doom, Doom II, Final Doom | PrBoom+ 2.6.66 | github.com/coelckers/prboom-plus | GPL 2 |
| Duke Nukem 3D | EDuke32 | voidpoint.io/terminx/eduke32 | GPL 2, and the Build engine's licence (BUILDLIC.TXT, Ken Silverman: free copies only) |
| GLExcess | GLExcess 1.0, with freeglut 2.8.1's shapes | glexcess.com | GPL 2; freeglut: X11 licence |
| Gunroar | Kenta Cho's Gunroar in M-HT's version for D 2 and SDL2, with sukoshi1507's port | github.com/M-HT/gunroar | BSD 2-Clause (the game and the patch) (`ports/gunroar/LICENSES-libraries.txt`) |
| Hexen, Deathkings, Heretic | dsda-doom 0.25.6 | github.com/kraflab/dsda-doom | GPL 2 |
| Homeworld | Gardens of Kadesh, the HomeworldSDL fork of Relic's source | gitlab.com/gardens-of-kadesh/gardens-of-kadesh | Relic End-User License Agreement (non-commercial use only), MIT on top for contributed code |
| Homeworld's cutscenes | FFmpeg 7.1.1 (Bink's demuxer and decoders, libswscale; shared libraries in the package's lib/) | ffmpeg.org | LGPL 2.1 or later |
| Maldita Castilla, Cursed Castilla, Undertale, Bar Hop | gmloader-next, with JeodC's OpenSL ES layer from Ganimoth's gmloader-next | github.com/gmcnaught/gmloader-next, github.com/Ganimoth/gmloader-next | GPL 2; Khronos' OpenSL ES headers: MIT-style. GameMaker's Android runner beside it comes from PortMaster's port of Cursed Castilla (github.com/PortsMaster/PortMaster-New), as it distributes it; Undertale's comes from PortMaster's port of Undertale, the same way; Bar Hop's comes with the game's download |
| MDK | MDK SDL with the MiSTer port | github.com/nautilusbits/mdk-sdl (built from the github.com/asturur/mdk-sdl fork) | GPL 3 |
| MechWarrior 2 | MW2-Port | github.com/BatMahn/MW2-Port | GPL 2 or later |
| Neverball | Neverball 1.6.0, with SDL2_ttf, FreeType and libjpeg-turbo linked in | github.com/Neverball/neverball | GPL 2 or later; the data's pieces under their own free licences (in the package, `licenses-Neverball/`). SDL2_ttf: zlib; FreeType: its own licence; libjpeg-turbo: BSD |
| Noiz2sa | Kenta Cho's Noiz2sa in ledyba's SDL2 version, with sukoshi1507's port, and shinichiro.h's libBulletML | github.com/ledyba/noiz2sa | BSD 2-Clause (the game and the patch); libBulletML: BSD 3-Clause; TinyXML and Boost's smart_ptr: their own (`ports/noiz2sa/LICENSES-libraries.txt`) |
| ROPES, INVORB, IMBALL and REFREV | One Button for All, SDL2 adaptation by sukoshi1507 | github.com/abagames/one-button-for-all | MIT |
| Tomb Raider | OpenLara | github.com/XProger/OpenLara | BSD 2-Clause |
| X-Wing | OpenXW with the MiSTer port | github.com/elyosh/OpenXW and github.com/asturur/openxw-mister | GPL 3 |
| PARSEC47 | Kenta Cho's PARSEC47 in M-HT's version for D 2 and SDL2, with sukoshi1507's port, and shinichiro.h's libBulletML | github.com/M-HT/parsec47, github.com/ledyba/noiz2sa (libBulletML) | BSD 2-Clause (the game and the patch); libBulletML: BSD 3-Clause; TinyXML, Boost's smart_ptr and the Mersenne Twister: their own (`ports/parsec47/LICENSES-libraries.txt`) |
| SINE CIRCUS, MAZTIC and SKI ZONE | Petit Games, SDL2 adaptation by sukoshi1507 | github.com/abagames/petit-game-lib | MIT |
| DARUMATRON | Petit Games, SDL2 adaptation by sukoshi1507 | github.com/abagames/darumatron | MIT |
| Plants vs. Zombies | PvZ-Portable 0.2.7 in nullptr97j's fork, with libopenmpt 0.7.13, fmt 11.2.0, miniz and stb_image | github.com/wszqkzqk/PvZ-Portable, github.com/nullptr97j/PvZ-PortMaster, github.com/OpenMPT/openmpt, github.com/fmtlib/fmt | LGPL 3; its framework: PopCap Games Framework License 1.1. libopenmpt: BSD 3-Clause; fmt, miniz and stb_image: MIT. This product includes portions of the PopCap Games Framework, © 2005-2009 PopCap Games, Inc. All rights reserved. (http://popcapframework.sourceforge.net/) |
| Quake II and its mission packs | Yamagi Quake II 8.60 | github.com/yquake2 | GPL 2 |
| Quake III Arena, Team Arena | ioquake3 | github.com/ioquake/ioq3 | GPL 2 |
| Quake and its mission packs | QuakeSpasm 0.97.0 | github.com/sezero/quakespasm | GPL 2 |
| rRootage | Kenta Cho's rRootage with sukoshi1507's port, and shinichiro.h's libBulletML | github.com/abagames/rrootage, github.com/senquack/rRootage-for-Handhelds (libBulletML) | BSD 2-Clause (the game and the patch); libBulletML: BSD 3-Clause; TinyXML, Boost's smart_ptr and the Mersenne Twister in them: their own (`ports/rrootage/LICENSES-libraries.txt`) |
| Sunstreak | sukoshi1507's port of their own game, with quickjs-ng | github.com/sukoshi1507/sunstreak-pinedra, github.com/quickjs-ng/quickjs | MIT, both |
| Titanion | Kenta Cho's Titanion, M-HT's D 2 and SDL2 version with sukoshi1507's patch | github.com/M-HT/titanion | BSD 2-Clause (game and patch). See `ports/titanion/LICENSES-libraries.txt` for dependencies. |
| Torus Trooper | Kenta Cho's Torus Trooper in M-HT's version for D 2 and SDL2, with sukoshi1507's port, and shinichiro.h's libBulletML | github.com/M-HT/torus_trooper, github.com/ledyba/noiz2sa (libBulletML) | BSD 2-Clause (the game and the patch); libBulletML: BSD 3-Clause; TinyXML, Boost's smart_ptr and the Mersenne Twister: their own (`ports/torustrooper/LICENSES-libraries.txt`) |
| TUMIKI Fighters | Kenta Cho's TUMIKI Fighters in M-HT's version for D 2 and SDL2, with sukoshi1507's port, and shinichiro.h's libBulletML | github.com/M-HT/tumiki_fighters, github.com/ledyba/noiz2sa (libBulletML) | BSD 2-Clause (the game and the patch); libBulletML: BSD 3-Clause; TinyXML, Boost's smart_ptr and the Mersenne Twister: their own (`ports/tumiki/LICENSES-libraries.txt`) |
| Voodoo Lights | Sérgio Duarte's screensaver of 1997, its sources as released | discmaster.textfiles.com (the CD "The Best of Down Under Games") | as stated there |
| Z-LOCK | Jumpei Isshiki's Z-LOCK, M-HT's D 2 and SDL2 version with sukoshi1507's patch | github.com/M-HT/z-lock | BSD 2-Clause (game and patch). See `ports/zlock/LICENSES-libraries.txt` for dependencies. |
<!-- /titles -->

The engines link against the Pinedra driver's OpenGL library (`libGL.so.1`), the platform's system
library, under the GNU Lesser General Public License, version 3 (github.com/catallo/pinedra-gpu).

## Ports by others (referenced, not included)

<!-- titles: notice_port -->
| Title | Port | Where | Licence |
|---|---|---|---|
| Beast Busters - Second Nightmare | Tourniquet's port for the HyperNG64 core | github.com/ppriest/hng64-pinedra | GPL 3 or later, with parts under LGPL 2.1 or later, LGPL 3 and BSD 3-Clause |
| Blood, Cryptic Passage | WindyCityJess's port of NBlood (nukeykt's port of Blood, on EDuke32's engine) for the Pinedra GPU, on ItsDanik's MiSTer port of it, with NBlood's nblood.pk3 | github.com/WindyCityJess/MiSTer-Boomer-Shooter-Collection | GPL 2 (the game code), and the Build engine's licence (buildlic.txt, Ken Silverman: free copies only) |
| Border Down | hust's port for the SPEC VR2 core | archive.org/details/borderdown-mister | AGPL 3 |
| Buriki One | Tourniquet's port for the HyperNG64 core | github.com/ppriest/hng64-pinedra | GPL 3 or later, with parts under LGPL 2.1 or later, LGPL 3 and BSD 3-Clause |
| Celeste | gmcnaught's port: Mono 6.12, FNA3D 21.03, FAudio, FMOD_SDL, Harmony, fnapatches, LZ4 | github.com/gmcnaught/celeste-mister | downloaded at the install, not in Pinedra Collection's package. The port's code: MPL 2.0; the others MIT, zlib, BSD and Ms-PL. FMOD Studio 1.10.14's libraries (Firelight Technologies Pty Ltd) are not free software: FMOD's licence, non-commercial use |
| Chaos Field | hust's port for the SPEC VR2 core | archive.org/details/chaosfield-mister | AGPL 3 |
| Crazy Taxi, the arcade game | Pinedra's port for the SPEC VR2 core | gitlab.com/catallo/crazy-taxi-naomi-port | as stated there |
| Crazy Taxi, the Dreamcast game | Pinedra's port for the SPEC VR2 core, on the crazy-taxi-decomp project's decompilation | gitlab.com/catallo/crazy-taxi-dreamcast-port | as stated there |
| Capcom vs. SNK 2 | gibletto's | github.com/gibletto/cvs2-naomi-dc | AGPL 3 |
| Capcom vs. SNK Pro | gibletto's | github.com/gibletto/cvs-naomi-dc | AGPL 3 |
| Resident Evil Code Veronica X | gibletto's port, on the recvx-decomp decompilation by fmil95 and contributors | github.com/gibletto/recvx-decomp | MIT for the decompilation |
| Daytona USA | 230-v's port for the SPEC VR2 core | github.com/230-v/Daytona-USA-pinedra | as stated there |
| Fatal Fury - Wild Ambition | Tourniquet's port for the HyperNG64 core | github.com/ppriest/hng64-pinedra | GPL 3 or later, with parts under LGPL 2.1 or later, LGPL 3 and BSD 3-Clause |
| Giga Wing 2 | Tourniquet's port for the SPEC VR2 core | gitlab.com/DecompRecomp/gigawing2-recomp | as stated there |
| Gradius IV | Tourniquet's port for the Hornet core | github.com/ppriest/konamihornet-pinedra | GPL 3 or later, with parts under LGPL 3, BSD 3-Clause and MIT |
| KOF Neowave | Tourniquet's port for the SPEC VR2 core | gitlab.com/DecompRecomp/kofnw-recomp | as stated there |
| Lumines and Lumines II | Tourniquet's ports of the PSP games, decompiled | gitlab.com/DecompRecomp/lumines-recomp | as stated there |
| Marvel vs. Capcom 2 | gibletto's | github.com/gibletto/mvc2-naomi-dc | AGPL 3 |
| NBA Play By Play | Tourniquet's port for the Hornet core | github.com/ppriest/konamihornet-pinedra | GPL 3 or later, with parts under LGPL 3, BSD 3-Clause and MIT |
| OutRun 2006 Coast 2 Coast | ArkRetro's ORC2CDC, built for the SPEC VR2 core | github.com/albconde/ORC2CDC | ORC2CDC has no licence of its own and is published with ArkRetro's permission; the rest as stated in the package's `licenses/` |
| Pilotwings 64 | Turbochop's port, on the pw64 decompilation by Garrett Smith and contributors | github.com/Turbochop/pilotwings64-pinedra | MIT for the decompilation |
| Power Stone 2 | kimchiman52's port for the SPEC VR2 core, on Subarasheese's powerstone2-decomp and its native port; it holds the Sonic Adventure decompilation's SH-4 maths library (used with its author's permission to that project) and code made from the game's program file | github.com/kimchiman52/powerstone2-mister | no licence stated (the decompilation, the SPEC VR2 port kit it builds on) |
| Roads Edge | Tourniquet's port for the HyperNG64 core | github.com/ppriest/hng64-pinedra | GPL 3 or later, with parts under LGPL 2.1 or later, LGPL 3 and BSD 3-Clause |
| Samurai Shodown 64 | Tourniquet's port for the HyperNG64 core | github.com/ppriest/hng64-pinedra | GPL 3 or later, with parts under LGPL 2.1 or later, LGPL 3 and BSD 3-Clause |
| Samurai Shodown 64 - Warriors Rage | Tourniquet's port for the HyperNG64 core | github.com/ppriest/hng64-pinedra | GPL 3 or later, with parts under LGPL 2.1 or later, LGPL 3 and BSD 3-Clause |
| Super Geometry Dust | Turbochop's port of wermy's game | github.com/Turbochop/super-geometry-dust-pinedra | as stated there |
| Teraburst | Tourniquet's port for the Hornet core | github.com/ppriest/konamihornet-pinedra | GPL 3 or later, with parts under LGPL 3, BSD 3-Clause and MIT |
| Thrill Drive | Tourniquet's port for the Hornet core | github.com/ppriest/konamihornet-pinedra | GPL 3 or later, with parts under LGPL 3, BSD 3-Clause and MIT |
| Virtua Fighter 4 - Final Tuned (Pinedra Edition) | Tourniquet's port for the SPEC VR2 core | gitlab.com/DecompRecomp/vf4ft-recomp | as stated there |
| Virtual-On Oratorio Tangram | 230-v's port for the SPEC VR2 core | github.com/230-v/Virtual-on-Pinedra | as stated there |
| Virtua Tennis 2 | Tourniquet's port for the SPEC VR2 core | gitlab.com/DecompRecomp/vtennis2-recomp | as stated there |
| Xtreme Rally | Tourniquet's port for the HyperNG64 core | github.com/ppriest/hng64-pinedra | GPL 3 or later, with parts under LGPL 2.1 or later, LGPL 3 and BSD 3-Clause |
| Zero Gunner 2 | Tourniquet's port for the SPEC VR2 core | gitlab.com/DecompRecomp/zerogunner2-recomp | as stated there |
<!-- /titles -->

The catalogue pins each tested release by its SHA-256. Pinedra Collection downloads it from its author's
repository when a player installs the game.

The Pinedra SPEC VR2 core, which some of the titles run on (`ports/CORES.md`), comes with Pinedra Collection's release
as its own repository releases it (github.com/pinedra-collection/pinedra-gpu-spec-vr2, the core file pinned by SHA-256
in `ports/vr2core`), under that repository's terms.

The Pinedra Hornet core comes the same way (github.com/pinedra-collection/pinedra-gpu-hornet, `ports/hornetcore`), under
GPL 3, with its licences beside it.

So does the Pinedra HyperNG64 core (github.com/pinedra-collection/pinedra-gpu-hng64, `ports/hng64core`), under GPL 3 but
for its triangle setup, span walker and span rasteriser, which come from SpinalVoodoo
(github.com/fayalalebrun/SpinalVoodoo) and are under CERN-OHL-W-2.0. Its licences lie beside it.

Pinedra GPU's core with the OpenGL ES 2 profile, which some others run on, comes with its driver as a release of its
own (pinned by SHA-256 in `ports/es2core`): the core under GPL 3, the driver under LGPL 3, Mesa 21.3.9 around it mostly
under MIT. Source: github.com/catallo/pinedra-gpu.

## Pinedra Collection's own components

| Component | Licence |
|---|---|
| projectM 2.2.1 and its presets, the music player's visualizer (github.com/projectM-visualizer/projectm, built by the recipe in `ports/projectm`) | LGPL 2.1 (the presets come with projectM; their individual authors' terms are not all stated) |
| innoextract (GOG's setup files) | zlib |
| lhasa (LHA archives) | ISC |
| 7-Zip's 7zr (7z archives) | LGPL 2.1 |
| stb_image, stb_image_write, stb_truetype | MIT or public domain |
| DejaVu fonts | Bitstream Vera licence, public domain changes |
| libogg, libvorbis (Abuse music cache and cdrip, a CD image's music as Ogg) | BSD 3-Clause |
| Mozilla's CA certificate list, as the curl project extracts it (`pinedra/cacert.pem`) | MPL 2.0 |

## The runtime dev bundle (`runtime.lock`)

SDL2 2.30.9 (with Pinedra's video, input and audio drivers), SDL2_image, SDL2_mixer (with minimp3 and
stb_vorbis), sdl12-compat, SDL_mixer 1.2, OpenAL Soft, Mesa GLU's tessellator, libogg and libvorbis, under
their licences (zlib, LGPL 2 for OpenAL Soft, SGI Free Software License B for GLU, BSD for the rest); the
texts are in the bundle's `licenses/`. The bundle's libGL.so.1 is a link stub of the Pinedra driver.

## What Pinedra Collection downloads for a player

- **Shareware and freeware game data**, from the hosts the catalogue names (id Software's archives on
  a mirror, the Internet Archive, the games' own sites), each checked by SHA-256 and kept with its own
  licence file. Which, game by game, is at the end of this list.
- **The EAWPats instrument set** for MIDI music (Doom's games, Duke Nukem 3D), from Gentoo's mirrors, the
  first time a MIDI game or tune plays. EAWPats is free to use and pass on but not to sell; some of its
  instruments are derived from Gravis patches, whose own terms are unclear. Pinedra does not host it.
<!-- titles: notice_data -->
- **A7Xpg** images and audio by Kenta Cho, BSD 2-Clause. The download includes the licence.
- **AREA2048** game data from HELLO WORLD PROJECT, BSD 2-Clause. Voice data credited to Andrew Walker. The download includes the licence.
- **Bar Hop** (free, Hypnotic Owl's) with GameMaker's Android runner, YoYo Games', and a picture of the game, from
  PortMaster's port on GitHub, which has the author's permission to pass the game on. The game is checked by SHA-256.
- **Cave Story**: the whole game (freeware).
- **Doom**: the shareware episode.
- **Duke Nukem 3D**: the shareware episode.
- **GLExcess**: its textures and soundtrack.
- **Gunroar's files** (its picture, music and sounds, Kenta Cho's, BSD 2-Clause), from the port's release on GitHub,
  checked by SHA-256.
- **Heretic**: the shareware episode.
- **Maldita Castilla**: the whole game (freeware, Locomalito's, CC BY-NC-ND 4.0).
- **Noiz2sa's files** (its pictures, music, sounds and bullet patterns, Kenta Cho's, BSD 2-Clause), from the port's
  release on GitHub, checked by SHA-256.
- **PARSEC47's files** (its picture, music, sounds and bullet patterns, Kenta Cho's, BSD 2-Clause), from the port's
  release on GitHub, checked by SHA-256.
- **Quake II's demo** comes with Pinedra GPU's package (id Software's demo licence: free copies with
  its licence beside them).
- **Quake III Arena**: the demo.
- **Quake**: the shareware episode.
- **rRootage's files** (its pictures, sounds and bullet patterns, Kenta Cho's, BSD 2-Clause), from the port's release
  on GitHub, checked by SHA-256.
- **Sunstreak's files** (its rules, pictures, music and sounds), from its author's release on GitHub, checked by
  SHA-256. MIT, as the port.
- **Titanion** images and audio by Kenta Cho, BSD 2-Clause. The download includes the licence.
- **Torus Trooper's files** (its picture, music, sounds and bullet patterns, Kenta Cho's, BSD 2-Clause), from the
  port's release on GitHub, checked by SHA-256.
- **TUMIKI Fighters' files** (its stages, toys, bullet patterns, music and sounds, Kenta Cho's, BSD 2-Clause), from
  the port's release on GitHub, checked by SHA-256.
- **Voodoo Lights' five textures** (the draft above), from discmaster.textfiles.com's archive of the CD
  it came on, each checked by SHA-256. They are the author's, license as stated there.
- **Z-LOCK** game data from HELLO WORLD PROJECT, BSD 2-Clause. The download includes the licence.
<!-- /titles -->

Commercial game data is never included or downloaded: it comes from the player's own copy.

Beside that, the program of the Hornet board's games (`ports/hornet`) comes with four small files from its port's
repository: the default contents of the four boards' settings memory (8192 bytes each), as the games wrote it at a
first start. The games' ROMs come from the player's own copy.

## The logo and the name

The Pinedra logo, its palette and the name are not under the code's licence: `assets/branding/BRAND.md`.
