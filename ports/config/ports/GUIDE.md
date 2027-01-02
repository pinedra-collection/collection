# Writing a port.toml

How to fill in `ports/<id>/port.toml` for a new title, in the order that works best. The rest of that folder is in
[CONTRIBUTING.md](../../../CONTRIBUTING.md). [README.md](README.md) has a whole file as an example, and [every key](#every-key) is at the end of this page.

1. [Before you start](#1-before-you-start)
2. [The package and its port](#2-the-package-and-its-port)
3. [The game](#3-the-game)
4. [What shows that it is installed](#4-what-shows-that-it-is-installed)
5. [How the files get there](#5-how-the-files-get-there)
6. [Settings](#6-settings)
7. [The picture](#7-the-picture)
8. [Music](#8-music)
9. [The documents](#9-the-documents)
10. [Check it](#10-check-it)
11. [Several games in one package](#11-several-games-in-one-package)

Sections 2, 3, 4 and the catalogue row in 9 are needed. The rest is only for a title that has a use for it: leave a
key out rather than empty. The core attributes are the exception, see section 3.

## 1. Before you start

Have these at hand:

- Python 3.11 or later, for `tools/titles.py`.
- An editor that reads the schema, such as VS Code with Even Better TOML. It shows what a key means and marks mistakes.
- The exact name and size in bytes of each file the player needs, from a version that you ran with the port:
  `stat -c '%s %n' FILE`.
- For a download, or where only one version works, its SHA-256: `sha256sum FILE`.

Then copy the `port.toml` of the title that is most like yours, and change it:

| Your title | Start from |
|---|---|
| A PC game, files from GOG or Steam | `homeworld`; with GOG's setup file `mdk` |
| A PC game, one file of one version | `cashcowdx` |
| An arcade game, a ROM set | `borderdown` |
| A console game, a disc's image | `lumines` |
| A free game that is downloaded | `maldita`, `abuse` |
| A port whose own setup installs it | `super-geometry-dust` |
| An engine with several games | `hexen` |

## 2. The package and its port

```toml
#:schema ../config/ports/port.schema.json
id = "mygame"
programs = ["mygame"]

[port]
authors = ["somebody"]
repo = ["https://github.com/somebody/mygame-mister"]
installed-file = "mygame"
```

- `id` is the folder's name, and `build.sh` makes `<id>-mister`. Titles are sorted by it.
- `programs` are the processes `run.sh` starts, by their file names.
- `authors` are the people who made the MiSTer port, not the game. There is at least one: Ported by in the Games page's
  menu lists the games by them. For an upstream engine that is built here they are those who built it for the MiSTer, and
  `repo` has the upstream's address.
- The game's page shows the port as "somebody's port", made from the author. Add `engine` where that doesn't fit: an engine
  (`engine = "QuakeSpasm 0.97.0"`), or a port with several authors.
- `installed-file` is a file in `/media/fat/pinedra/<id>/` that is there once the port is.

`delivery` says how the program gets onto the MiSTer. `tools/titles.py` compares it with the port's `build.sh`:

| The program | `delivery` |
|---|---|
| Is built here and is in Pinedra's package | leave it out |
| Is a release that `build.sh` pins in `source.txt` | `"download"` |
| Is such a release, and its own setup installs it | `"setup"` |

Add `own-main = true` only when the port brings its own MiSTer main program.

## 3. The game

```toml
[[game]]
title = "My Game"
platform = ["PC"]
categories = ["Platformers"]
developers = ["A Studio"]
publishers = ["A Publisher"]
year = 1997
blurb = """
A Studio's 1997 platformer: a fox crosses six islands. The D-pad moves, A jumps, Start pauses. It needs mygame.dat
from your own copy. somebody's port: https://github.com/somebody/mygame-mister
"""
size-mb = 40
```

- `platform` is what the original game came out on: `"PC"`, `"Arcade (NAOMI)"`, `"GameCube"`. Of several, those whose
  version the port plays.
- `categories` is where players find the game in the Games page's menu: `"First-person shooters"`, `"Shoot 'em ups"`,
  `"Lightgun"`, `"Fighting"`, `"Platformers"`, `"Action & adventure"`, `"Racing, flying & sports"`, `"Strategy & simulation"`,
  `"Puzzle & skill"`, `"Arcade"`, `"Doujin"` or `"Demos"`. One is enough. Name more where players look for it in each.
  `"Doujin"` is for the games of hobby developers in Japan, and stands beside the kind of game.
- `developers`, `publishers` and `year` are the original game's first release, not the port's. Look them up, and name the
  page in a `[[game.source]]` (below). `publishers` has each region's publisher where they differ, but no distributor.
- These, `title` and `blurb` are in every file, as `authors` and `repo` are. What you can't find out stays empty (but `authors`): `[]`,
  or `""` for the year and the blurb. Don't guess.
- `blurb` is the text on the game's page: what the game is, who ported it, the controls a player has to know, the
  port's address. Line breaks count as spaces.
- `size-mb` is the space the installed files take.

The page for the credits goes behind the keys above, one table for each page:

```toml
[[game.source]]
reference = ["developer", "publisher", "year"]
url = "https://en.wikipedia.org/wiki/My_Game"
note = "The PC version"
```

`note` is for what the page leaves open: which release or region it is about, or what other pages say.

`cores` is only for a game that doesn't run on the shared core as "p_" and its title:

| | |
|---|---|
| It needs OpenGL ES 2 | `cores = [{ gpu = "es2" }]` |
| It is a Dreamcast or NAOMI program for the SPEC VR2 core | `cores = [{ gpu = "vr2" }]` |
| It is a game of Konami's Hornet board | `cores = [{ gpu = "hornet" }]` |
| It is a game of SNK's Hyper Neo Geo 64 | `cores = [{ gpu = "hng64" }]` |
| The port expects another core name | `cores = [{ name = "ACGC" }]` |
| "p_" and the title have more than 31 characters, which is what MiSTer keeps | `cores = [{ name = "p_Shorter" }]` |

## 4. What shows that it is installed

```toml
[game.data]
missing-msg = "mygame.dat from your copy"
editions = [{ edition = "Full game", file = "mygame.dat" }]
```

Paths are relative to the game's data folder, `/media/fat/games/pinedra/<id>/`. The first edition whose file is there
counts, so put the full game before its demo. `missing-msg` completes "Data missing: put ... into
the data folder", so it has no full stop.

Editions that lie beside each other, each playable alone, have no `file` but an `id`, and each file in section 5 names
the one it belongs to:

```toml
[game.data]
missing-msg = "one or both folders named 1995 and 1998"
side-by-side = true
editions = [
  { id = "1998", edition = "1998" },
  { id = "1995", edition = "1995 CD" },
]
```

An edition is there once all its `required` files are. The page names those that are there, Install game files stays
until all are, and one that is incomplete doesn't stop another.

If a bundled program contains the complete game, set `built-in = true` in `[game.data]` and give one
edition without a file. Collection can then launch the game before its first save. Leave out `missing-msg`
and the install and download sections. The data folder still holds the player's files:

```toml
[game.data]
built-in = true
editions = [{ edition = "Free game" }]
```

## 5. How the files get there

| The game's files | Write |
|---|---|
| Are the player's own | `[game.install]` |
| Are free to download | `[[game.download]]` |
| Are sold, with a free demo or shareware episode | both |

### The player's own files

Three parts: what the window says, which files are taken, what is done with them.

```toml
[game.install]
source = "gog-installed"
prerequisites = "My Game is on GOG and Steam. Version 1.1 works."
prerequisites-short = "mygame.dat (12,345,678 bytes) from the game's folder"

[[game.install.file]]
match = "mygame.dat"
required = true
case = "lower"
releases = [{ size = 12345678 }]

[[game.install.step]]
do = "place-files"
```

`source` picks the window's sentences:

| The files come from | `source` | The window says |
|---|---|---|
| A ROM set, a disc's image, or a PC game's single file | `"copy-only"` | Copy ... into the install folder. |
| A game installed from Steam | `"pc"` | From an install on a PC (Steam): copy ... |
| A game installed from GOG or Steam | `"gog-installed"` | From an install on a PC (GOG or Steam): copy ... |
| A game from itch.io, unpacked on a PC | `"itch"` | From itch.io, unpacked on a PC: copy ... |
| The same, or GOG's setup file as it is | `"gog-setup"` | Both ways. `setup-file` names the setup file you tried |

`prerequisites-short` is the "..." in those sentences, so it has no full stop.

**Which file.** `match` is its name, in any case, and `*`, `?` and `[..]` work. Players copy folders in every layout, so a
common name needs more: `in`, the folder it lies in, or `beside`, a file next to it.

**The right version.** Where only one works, say which. Another file then stays in the install folder:

| Check | Key |
|---|---|
| Its size | `releases = [{ size = 12345678 }]` |
| Its size and content | `releases = [{ size = 12345678, sha256 = "..." }]` |
| The PSP disc's id | `psp-disc = "ULUS-10002"` |
| The Dreamcast disc of a `.gdi` or `.cue` | `dreamcast-disc = { product = "T1211N", version = "V1.000" }` |
| Anything else | `check = "NAME"`, a C function in `install_code.inc`, as `cursedcastilla` has |

The size is enough in most cases. The others read the file, so they don't take one that is still inside a setup file
or a `.7z`.

**Many files.** `match` takes a list where the other keys are the same. A folder in front of a name is looked for below `in`
and made below `target-folder`:

```toml
[[game.install.file]]
edition = "1998"
match = ["VGA.PAC", "RESOURCE/TITLE.LFD", "MISSION/*.TIE"]
in = "1998"
target-folder = "1998"
required = true
case = "upper"
```

`edition` is for editions side by side alone. There, `complete = true` instead of `required` marks a file that is the whole
edition, such as a CD's image beside the same files copied one by one. Where GOG's setup file has an edition's folders at
its top, without the folder that `in` names, `setup-folders` says so.

`install_code.inc` is the exception: a normal new title is data only. Only `cursedcastilla`, `cvs2`,
`cvspro` and `pvz` have one. If none of the keys above can tell the right file, explain why in the pull request that adds
the code.

**Where it goes.** `target-folder` is a folder in the data folder. The SD card doesn't tell `A` from `a`, but a USB drive may: give
the name the way the program opens it, with `case`, or with `target`, its new name, where it is mixed.

**Needed or not.** `required = true` on each file the game can't start without.

Examples from the titles here:

```toml
# homeworld: optional videos, only from a folder "movies"
[[game.install.file]]
match = "*.bik"
in = "movies"
target-folder = "Movies"
case = "lower"
```

```toml
# borderdown: a BIOS set that other games take too: it is copied and stays in the install folder
[[game.install.file]]
match = "naomi.zip"
case = "lower"
shared = true
```

```toml
# lumines: a disc's image under any name, known by the disc's id
[[game.install.file]]
match = "*.iso"
target = "lumines.iso"
psp-disc = "ULUS-10002"
```

```toml
# cashcowdx: one version, sold in two shops
[[game.install.file]]
match = "cashcowdx.pck"
required = true
target = "CashCowDX.pck"
releases = [
  { name = "gog", size = 24861488, sha256 = "4436b7509cab462f3efb1c56a0aba2997407ace231f6a16c35f4b1796d2d5b6c" },
  { name = "steam", size = 24861552, sha256 = "42d24736b977e55827cb072dd567f5c8816f231c0cdc565be189bb0341b8ef8e" },
]
```

```toml
# cvs2: a whole folder, known by a file in it: a disc's image in several files
[[game.install.file]]
folder-with = "*capcom*snk*/*.gdi"
target-folder = "disc"
```

With `folder = "VOICE"` it is only the folder `VOICE` beside that file.

**The steps**, in this order. `place-files` is always there:

| `do` | When | See |
|---|---|---|
| `"place-files"` | Always | |
| `"rip-cd-music"` | The music is a CD image's audio tracks | `quake` |
| `"extract-cd-folders"` | The files are in a CD image's data track | `openlara` |
| `"prepare"` | `ports/<id>/prepare.sh` makes what the program reads. Write it exactly when that script exists | `borderdown` |

`prepare.sh` runs after an install, not after an update of the port. What a new version has to do when it needs one more
file is in [`CONTRIBUTING.md`](../../../CONTRIBUTING.md), "How an update reaches a player".

### Free files

`kind = "game"` gives the page the button "Get the game", `kind = "demo"` the button "Get the demo". Only link to files
that are free to have, at an address that keeps the same file: a release's asset, not "latest". A download whose SHA-256
is another one is refused.

A few files out of an archive, a `.zip` or `.tar.gz`:

```toml
# maldita
[[game.download]]
kind = "game"

[[game.download.step]]
do = "fetch"
url = "https://github.com/gmcnaught/maldita.castilla-mister/releases/download/v0.4.2/MalditaCastilla-MiSTer-v0.4.2.zip"
size = 64445081
sha256 = "a1f4eb5c9d7700af964bc0f2fc711707224b2eaf2280321f0a1e6b63ef4a40a0"

[[game.download.step]]
do = "place-files"
folder = "games/gmloader"
files = [
  { name = "mygame.apk", size = 2219310 },
  { name = "saves/game.droid", target = "game.droid", size = 49439338 },
]
```

A whole folder instead, with the size of its files in all:

```toml
# abuse
[[game.download.step]]
do = "place-folder"
folder = "Abuse-1.0.9-Linux/share/abuse"
size = 88468626
```

A port with `delivery = "setup"` that brings the game along has one step and nothing else:

```toml
# super-geometry-dust
[[game.download]]
kind = "game"

[[game.download.step]]
do = "run-port-setup"
```

Less common, between or after those: `unpack-inner` for an archive in the archive (`quake`, `doom`), `skip` for an
installer's script in front of it (`q3`), `fetch-file` for more files beside a folder (`glexcess`). List a licence that
asks to go along with the files.

## 6. Settings

Every game on the shared core has the common rows without an entry. `run.sh` gets the player's choices from one line,
before it starts the game:

```sh
. /media/fat/pinedra/settings.sh "${PND_GAME:-mygame}"      # the game's id
```

| Row | What `settings.sh` sets | What is left for the port |
|---|---|---|
| Resolution | `pnd_w` and `pnd_h` (neither: 640 x 480), `PND_240P=1` for 640 x 240 | Open the window at that size |
| Vertical sync | `PND_VSYNC` | Nothing: the driver does it |
| Show FPS | `pnd_fps`, 0 or 1 | Turn on the game's own counter, or set `PND_HUD=1` for the driver's (`ports/a7xpg/run.sh`) |
| Frame rate | `PND_HZ`, only when the player picked a rate | Nothing: the driver does it, see below |
| Textures | `PND_TEX16` | Nothing: the driver does it |
| Analog video | Nothing: the daemon sets it in the core | Nothing |

**A locked frame rate, 30 for example, needs no limiter in the game.** With `PND_HZ=30` the driver shows every frame for
two refreshes at 60 Hz, and the game's swap waits for them. With Vertical sync Off it doesn't wait. The game takes its
speed from the clock, not from the number of frames. If it has a limiter of its own, `run.sh` turns that off when `PND_HZ`
is set. A game that can't do this is `paced`, below, and has neither the Vertical sync nor the Frame rate row.

The ES2 core's driver takes these too, but for Textures. On the SPEC VR2 core only Analog video is there. Which setting
reaches which core is in [`ports/CORES.md`](../../CORES.md).

Write `[game.settings]` for what differs:

| The game | Write |
|---|---|
| Draws only some sizes | `sizes = ["640x480", "960x720"]` |
| Can't draw a size between them, which a TV's visible area may ask for | `fixed-sizes = true` with `sizes` |
| Has a picture of 240 lines or fewer | `low-resolution = true` |
| Takes one step of its logic a picture | `paced = true` |
| Has no mipmapped texture, so the row Textures does nothing | `row = "none"` |

Leave `vsync` out: it is on for a new title.

A row of the game's own:

```toml
# donutdodo
[game.settings]
row = "donut-crt"

[[game.settings.setting]]
id = "donut-crt"
key = "crt_layout"
label = "CRT layout"
help = """
On moves the score bar down and the whole picture up a little, so that a CRT that hides the picture's edges
(overscan) shows the scores and a level's floor. Nothing is scaled. Leave it Off for HDMI.
"""
options = [
  { value = "0", label = "Off" },
  { value = "1", label = "On" },
]
```

The first option is the default. `row` puts the setting on the page, `vr2-rows` does on the SPEC VR2 core. The chosen
value is the line `crt_layout=1` in `/media/fat/pinedra/settings/<id>.cfg`. `settings.sh` doesn't know a title's own
rows, so `run.sh` reads the line itself (`ports/donutdodo/run.sh`).

`window-size` is for an engine that keeps the window's size in its own configuration file, as the Quakes do (`quake`,
`q2`). For one that keeps the height alone, in YAML:

```toml
[[window-modes]]                    # above the first [[game]]
id = "mygame"
sizes = ["640x480", "960x720"]

[game.settings.window-size]
files = ["user/config.yaml"]
format = "yaml"
height = "video.output_height"      # output_height below "video:"
modes = "mygame"
```

## 7. The picture

Every game needs one. The tile is 4:3. It comes from the game's own files if one of them has a picture that can be read. No
picture goes into Git.

```toml
[[game.artwork.picture]]
[[game.artwork.picture.layer]]
archive = "mygame.dat"
entry = "title.pcx"
fit = "contain"
```

- Leave `archive` out where the picture is a file of its own.
- `fit`: `cover` fills the tile and cuts what is too long, `contain` shows the whole picture with borders. Without it the
  picture is stretched.
- Several `picture` tables are tried one after the other. Several `layer` tables in one are drawn over each other, such as
  a logo over a darkened scene (`super-geometry-dust`).

Where the files have none, take one that is downloaded, usually from libretro-thumbnails, with the spaces in its address
as `%20`. `crop` takes a part of it, as `noiz2sa` does with its port's screenshot:

```toml
# animalcrossing
[game.artwork.thumbnail]
url = "https://raw.githubusercontent.com/libretro-thumbnails/Nintendo_-_GameCube/master/Named_Titles/Animal%20Crossing%20%28USA%29.png"
fit = "cover"
```

## 8. Music

For the Music Player. One line is enough for a folder of Ogg Vorbis, MP3 or WAV files:

```toml
[game.music]
sources = [{ format = "folder", at = "music" }]
tracks-ordered = true
tracks = [
  { file = "track02", title = "Opening" },
  { file = "track03", title = "First Island" },
]
```

- `tracks` is for files without titles of their own. `file` is the name without its ending. Say in a comment where the
  titles come from.
- `tracks-only = true` where the folder holds sounds too: only the listed pieces are shown.
- `{ format = "pcm", at = "media", rate = 48000 }` for a folder of `.pcm` files: 16-bit stereo sound without a header, which
  is why the rate is needed.
- `{ format = "folder", at = "data/music", in-program = true }` where the music comes with the program: the place is
  then in the program's folder, not in the data folder.
- `unreadable = "My Game"` instead of `sources` where the music is in a format that can't be played.

## 9. The documents

`[game.catalogue]` is needed. It is the game's row in `ports/README.md`:

```toml
[game.catalogue]
linked = true
description = "[somebody's port](https://github.com/somebody/mygame-mister) 1.0"
prerequisites = "your copy (GOG, Steam)"
```

`[documents]` has the player's guide and `NOTICE.md`. Its texts are Markdown and keep their line breaks:

```toml
[documents]
guide-entry = """
- My Game (somebody's port)
"""
guide = """
My Game needs `mygame.dat` (12,345,678 bytes) of version 1.1 from your own copy,
GOG's or Steam's. The demo's file of the same name does not work. To leave, open
the OSD and choose Quit to Pinedra Collection.
"""

[[documents.notice]]
table = "port"
for = "My Game"
work = "somebody's port 1.0"
from = "github.com/somebody/mygame-mister"
licence = "MIT"
```

- `guide` names the exact files, the versions that work and the ones that don't.
- `table` is `"engine"` for software that is built here and `"port"` for one its author releases. Write a row for each
  piece of software with a licence of its own.
- `notice-data` names game data that is downloaded for the player, with its licence.

Don't edit `ports/README.md`, `NOTICE.md` or `release/README.md` themselves: they are made from these texts for a release.

## 10. Check it

From the repository's top:

```sh
tools/titles.py                                     # reads every port.toml and names the first mistake
bash ports/mygame/install_test.sh                   # your install rules' own test
bash ports/config/tests/titles.sh                   # every file against the schema, with Python's jsonschema
bash ports/config/tests/run.sh                      # all host tests
```

The tests need Linux or WSL and a C compiler. A title with `[game.install]` gets an `install_test.sh`: that the right
file is found and lands under the right name, and that a wrong one stays where it is. `donutdodo/install_test.sh` is one
to start from. It makes its own stand-in files, never real game data.

| `tools/titles.py` says | It means |
|---|---|
| `KEY is no key here` | A misspelt key, or one in the wrong table. A key after a `[table]` line belongs to that table |
| `KEY is empty: leave it out` | Only the core attributes may be empty |
| `no KEY: where it is not known, []` | A core attribute is missing |
| `no engine: only one author can stand for it` | The port needs an `engine`, as it has no author or several |
| `the game id "ID" is in ... too` | A second game without an `id`, or one that another title has |
| `KEY is not a whole number` | `year = "1997"` for `year = 1997` |
| `id = "ID", but ports/ID/build.sh makes no ID-mister` | The `id` is not the one `build.sh` uses |
| `delivery = "...", but ports/ID/build.sh ...` | `delivery` and `build.sh` disagree |
| `the step "prepare" and ports/ID/prepare.sh go together` | One of the two is missing |
| `"STEP" is out of order` | The steps run in the order the message lists |

Then try it on a MiSTer: install the game from the files you named, and with a wrong version of them.

## 11. Several games in one package

Games that share an engine and its folder are one `port.toml` with several `[[game]]` tables, each with its own `data`,
`install` and so on. TOML puts a `[game.data]` into the `[[game]]` above it, so finish one game before the next.

- The main game has no `id` of its own: it is the package's, and `run.sh` starts it. Each other game needs an `id`, and
  `ports/<package>/<that id>.sh` starts it.
- An expansion that needs the full game names it: `expands = "hexen"`.
- Their files usually go into a folder each. `size-of` in `[game.data]` then names the one that counts as the game's
  size.

`hexen` has all three: Hexen, its expansion Deathkings, and Heretic.

## Every key

Made from `port.schema.json` by `tools/titles.py keys`, not to be edited here. A key in **bold** is needed wherever its
table is. `[[...]]` is a table that can be there several times; a short one is often written inline, as
`editions = [{ edition = "Full game", file = "mygame.dat" }]`.

<!-- keys -->

### The top of the file

| Key | Value | What |
|---|---|---|
| **`id`** | text | The folder below /media/fat/pinedra. The folder this file is in has the same name (but q2 and q3 are in quake2 and quake3). |
| `programs` | texts | File names of the processes it runs. The daemon makes them executable; the installer sees by them that a game runs. |
| `shares` | texts | Folders below /media/fat/pinedra it shares with other packages, such as gmloader. A core's folder follows from its gpu and is not named here. |
| **`port`** | table | The program that plays the package's games: who made it, where to reach them, how it gets onto the MiSTer. |
| `window-modes` | tables | An engine's window sizes in the order of its mode number. A game's window-size refers to them by id. |
| **`game`** | tables | The games, in the order the grid shows them. The packages are sorted by id. |
| `documents` | table | The package's parts of release/README.md (the guide) and NOTICE.md. The Markdown texts keep their line breaks. |

### `[port]`

The program that plays the package's games: who made it, where to reach them, how it gets onto the MiSTer.

| Key | Value | What |
|---|---|---|
| `engine` | text | What plays the games, as their page shows it: "QuakeSpasm 0.97.0". Without it, "AUTHOR's port", which needs exactly one author. |
| **`authors`** | texts | Who made the MiSTer port, by the names they go by. At least one, also for an upstream engine built here: who built it for the MiSTer. |
| **`repo`** | texts | The port's repository, or its release page where it has none. For an upstream engine built here, the upstream. [] where there is none. |
| **`installed-file`** | text | The file in the package's folder that shows the port is installed. |
| `delivery` | `"bundled"`, `"download"`, `"setup"` | How the program gets onto the MiSTer. Checked against ports/FOLDER/build.sh, which writes source.txt for the last two.<br>bundled: in Pinedra's own package<br>download: a pinned release, fetched and unpacked when a game is installed<br>setup: a pinned release whose own setup installs it |
| `own-main` | true or false | The port brings its own MiSTer main, which starts the game. The daemon then starts nothing. |

### `[[window-modes]]`

An engine's window sizes in the order of its mode number. A game's window-size refers to them by id.

| Key | Value | What |
|---|---|---|
| **`id`** | text | Its name in this file. |
| `c-name` | text | The C array's name, only where other code refers to it. |
| **`sizes`** | texts | ["320x240", "400x300", ...] |
| `groups` | numbers | Where the engine numbers them anew in each group, such as one for each aspect ratio: how many sizes each group has. |

### `[[game]]`

A game: one tile in Pinedra Collection.

| Key | Value | What |
|---|---|---|
| `id` | text | Unique among all games. Left out for the package's main game, which has the package's id and is started by run.sh. Another one is started by ID.sh. Its settings are kept in settings/ID.cfg. |
| **`title`** | text | The original game's title. |
| **`platform`** | texts | What the original game came out on: "PC", "Arcade (NAOMI)", "GameCube". Of several, those whose version the port plays. [] where it is not known. |
| **`categories`** | texts | Where the game is found in the Games page's menu, Category: one, or more where players look for it in each. Doujin is for the free or small games of hobby developers in Japan, beside the kind of game. |
| **`developers`** | texts | Who made the original game. [] where it is not known. |
| **`publishers`** | texts | Who published the original game. [] where it is not known. |
| **`year`** | whole number or `""` | The original's first release, not the port's. "" where it is not known. |
| `source` | tables | Where the credits that were looked up are from. |
| **`blurb`** | text | The description on the game's page: what it is, who ported it, the controls a player has to know, the port's address. "" for none. |
| `expands` | text | The id of the game whose full version this expansion needs. |
| `size-mb` | whole number | The space it takes on the card once installed, in MB. |
| `cores` | tables | Its entries in MiSTer's menu. The first is the one Pinedra Collection starts. Without any: "p_" and the title, on the shared core. |
| **`data`** | table | What shows that the game's files are there. |
| `install` | table | Install game files: the player puts their own copy into the install folder. What the window tells them, which files are taken and what is done with them. |
| `download` | tables | A second one is fetched in the same job. install.c's DEMO_WITH names the pair. |
| `settings` | table | The rows of the game's settings page beyond the ones every game has, and what holds for its picture. |
| **`artwork`** | table | The game's tile, 4:3: at least one of the two. |
| `music` | table | What the Music Player plays from the installed files. |
| **`catalogue`** | table | The game's row in ports/README.md. Its id and folder are filled in. |

### `[[game.source]]`

A page, and the credits it gives.

| Key | Value | What |
|---|---|---|
| **`reference`** | texts | The credits: "developer", "publisher", "year". |
| `url` | text | The page's address. Without one, note says where the credit is from. |
| `note` | text | Which release or region it is about, or what other pages say. |

### `[[game.cores]]`

An entry.

| Key | Value | What |
|---|---|---|
| `name` | text | The core's name, which MiSTer.ini's sections and the controller maps go by. Without it, "p_" and the title. At most 31 characters, "p_" counted, which is what MiSTer keeps. |
| `gpu` | one of the names listed | The FPGA core that draws.<br>gl: Pinedra GPU, which most games share<br>es2: Pinedra GPU with the OpenGL ES 2 profile<br>vr2: Pinedra SPEC VR2, for Dreamcast and NAOMI programs<br>hornet: Pinedra Hornet, for the games of Konami's Hornet board<br>hng64: Pinedra HyperNG64, for the games of SNK's Hyper Neo Geo 64 |

### `[game.data]`

What shows that the game's files are there.

| Key | Value | What |
|---|---|---|
| `built-in` | true or false | A bundled program includes all game data. Give one edition without a file, and no missing-msg, install or download. |
| `missing-msg` | text | What the page asks for when there is none. Needed, but for built-in. |
| `size-of` | text | The subfolder that counts as the game's size. Without it, the whole folder. |
| `side-by-side` | true or false | The editions lie beside each other, each with files of its own (edition in [[game.install.file]]). One is enough, and Install game files stays until all are there. |
| **`editions`** | tables | The editions of the data. The first that is found counts. |

### `[[game.data.editions]]`

An edition.

| Key | Value | What |
|---|---|---|
| `id` | text | With side-by-side: the name its files go by. |
| **`edition`** | text | As the page shows it: "Full game", "Shareware episode". |
| `file` | text | A file or folder that this edition has. Left out with side-by-side, with built-in, and for a port with its own main, which looks for itself. |

### `[game.install]`

Install game files: the player puts their own copy into the install folder. What the window tells them, which files are taken and what is done with them.

| Key | Value | What |
|---|---|---|
| **`source`** | one of the names listed | Where the files come from, which picks the window's sentences.<br>copy-only: the window names the files and no more: ROM sets, discs, and PC games' single files<br>pc: a PC installation, from Steam<br>gog-setup: GOG's setup file as it is, or a PC installation<br>gog-installed: a PC installation, from GOG or Steam: the setup file is not unpacked<br>itch: itch.io's download, unpacked on a PC |
| `setup-file` | text | With gog-setup: the setup file's name in the version tested. |
| **`prerequisites`** | text | Instructions: which copy of the game is needed, where it is sold, which versions work. |
| **`prerequisites-short`** | text | Instructions: the files to copy. It completes "Copy ... into the install folder", so it has no full stop. |
| `setup-folders` | tables | With gog-setup: a setup file without the folder that the files' in names. |
| `c-name` | text | The C array's name for the files, only where other code refers to it. |
| **`file`** | tables | What is looked for in the install folder and where it goes. Tried in this order. |
| **`step`** | tables | What is done, in the order it runs: place-files, rip-cd-music, extract-cd-folders, prepare. |

### `[[game.install.setup-folders]]`

A setup file.

| Key | Value | What |
|---|---|---|
| **`holds`** | text | The folder at its top that it is known by. |
| **`in`** | text | It is read as if all of it were in this folder. |

### `[[game.install.file]]`

One file, or every file its pattern matches. Which file: match, in, beside, holds, pak. The right version: releases, psp-disc, dreamcast-disc, check. Where it goes: target-folder, target, prefix, case, multi-disc.

| Key | Value | What |
|---|---|---|
| **`match`** | text or texts | The file's name in any case, with \* ? and [..]. Or a list of names for which the other keys are the same. "SUB/NAME": in a folder SUB below in, and the same below target-folder. |
| `edition` | text | With side-by-side: the id of the edition it belongs to. |
| `in` | text | The end of the path of the folder it must be in. Without it, any folder. |
| `beside` | text | A file that must be in the same folder, with \* ? and [..]. "../X": X beside the folder. |
| `holds` | text | For a .pak: an entry that identifies it in whatever folder it is. |
| `pak` | `"quake"`, `"quake2"` | For a .pak: the engine it must be for. Quake's and Quake II's Rogue packs have the same name and folder.<br>quake: Quake<br>quake2: Quake II |
| `required` | true or false | The game is complete only with it. Where no file is required, any one of them is enough. |
| `complete` | true or false | With side-by-side: this file alone is the whole edition. |
| `target-folder` | text | The folder it goes into. Without it, the data folder itself. |
| `target` | text | The name it is installed under, where the engine opens only one spelling. |
| `prefix` | text | Put before its name: "0" makes 002.mp3 of 02.mp3. |
| `case` | `"keep"`, `"lower"`, `"upper"` | The case its name is installed in.<br>keep: as it is<br>lower: lower case<br>upper: upper case |
| `shared` | true or false | Other games take it too, such as naomi.zip: it is copied and stays in the install folder. |
| `releases` | tables | The versions that are accepted. A file that is none of them stays in the install folder. |
| `psp-disc` | text | The image must be of the PSP disc with this id. |
| `dreamcast-disc` | table | A .gdi or .cue must be of this Dreamcast disc, by the header of its data track. Its tracks come along. |
| `multi-disc` | true or false | For a .gdi or .cue: the folder takes several discs. One whose tracks have the names of another disc's there stays in the install folder. |
| `check` | text | A look into the file that only code can do: static int NAME(const char \*path) in install_code.inc beside this file. For a file inside an archive it gets a path that does not exist. |

### `[[game.install.file.releases]]`

A version.

| Key | Value | What |
|---|---|---|
| `name` | text | Tells several apart: "gog", "steam". |
| **`size`** | whole number | In bytes. |
| `sha256` | text | Checked too when given, by all of a file's releases or by none. It costs time: 104 MB take the MiSTer seven seconds. |

### `[game.install.file.dreamcast-disc]`

A .gdi or .cue must be of this Dreamcast disc, by the header of its data track. Its tracks come along.

| Key | Value | What |
|---|---|---|
| **`product`** | text | The product number as the header has it: "T1211N". |
| `version` | text | Only this version: "V1.000". Without it, any. |

### `[[game.install.file]]`

Every file of a folder, in its own layout.

| Key | Value | What |
|---|---|---|
| **`folder-with`** | text | The file that marks the folder, with \* ? and [..]. "F\*/X": X in a folder F\*. |
| `folder` | text | Only this folder beside the file: what is in it goes into target-folder. Without it, everything beside the file. |
| `edition` | text | With side-by-side: the id of the edition it belongs to. |
| `required` | text | The game is complete only with the folder. The value is a file or folder at its top: it shows that the folder is in place, and the window names it when it is missing. Not with side-by-side. |
| `loose` | texts | The files and folders taken when the marking file lies in the install folder itself (or at a USB drive's top), by their whole names: other games' files lie there too, so without it the folder is not taken there. |
| `check` | text | A look into that file: static int NAME(const char \*path) in install_code.inc beside this file. |
| `target-folder` | text | The folder it goes into. Without it, the data folder itself. |

### `[[game.install.step]]`, `do = "place-files"`

Looks for the files above, unpacks setup files and archives, checks each file and moves it into place. Every game has it.

### `[[game.install.step]]`, `do = "rip-cd-music"`

Cuts a CD image's audio tracks to trackNN.ogg.

| Key | Value | What |
|---|---|---|
| **`cue`** | text | The cue sheet. |
| **`image`** | text | The image. |
| **`hint`** | text | What the page says while the music is missing. |
| **`target-folder`** | text | The folder the tracks go into. |

### `[[game.install.step]]`, `do = "extract-cd-folders"`

Takes folders out of a CD image's data track.

| Key | Value | What |
|---|---|---|
| **`cue`** | text | The cue sheet. |
| **`image`** | text | The image. |
| **`folders`** | texts | Their names. |
| **`until`** | text | The step is skipped once this file is in place. |

### `[[game.install.step]]`, `do = "prepare"`

Runs the port's prepare.sh, which makes what the program reads. There exactly when ports/FOLDER/prepare.sh is.

### `[[game.download]]`

Get the game or Get the demo: Pinedra Collection downloads files that are free to have.

| Key | Value | What |
|---|---|---|
| **`kind`** | `"game"`, `"demo"` | Which button it is. The guide lists the games of each.<br>game: Get the game<br>demo: Get the demo |
| `id` | text | For the second one only: its name in install.c. The first goes by the game's id. |
| `note` | text | Its own sentence in the window on where the files come from. |
| **`step`** | tables | What is done, in the order it runs: fetch, skip, unpack-inner, place-files or place-folder, fetch-file. Or run-port-setup alone. The connection is not trusted: every download is checked by its SHA-256. |

### `[[game.download.step]]`, `do = "run-port-setup"`

The game comes with the port (delivery = "setup"), whose setup installs it.

### `[[game.download.step]]`, `do = "fetch"`

Downloads the archive, a .zip or .tar.gz. The window names the URL's host.

| Key | Value | What |
|---|---|---|
| **`url`** | text | Its address. |
| **`size`** | whole number | In bytes. |
| **`sha256`** | text | Its SHA-256. |
| `target` | text | It is no archive but a file alone, which goes here. |

### `[[game.download.step]]`, `do = "skip"`

The .tar.gz starts after this many bytes, behind an installer's script.

| Key | Value | What |
|---|---|---|
| **`bytes`** | whole number | How many. |

### `[[game.download.step]]`, `do = "unpack-inner"`

The files are in a second archive inside the first.

| Key | Value | What |
|---|---|---|
| **`format`** | `"zip"`, `"lha"` | Its format. |
| **`file`** | text | Its name. |
| `second-half` | text | For a zip in two files: the one put behind the first. |

### `[[game.download.step]]`, `do = "place-files"`

Takes these files out of the archive and nothing else.

| Key | Value | What |
|---|---|---|
| `folder` | text | The folder in the archive they are in. Without it, its top. |
| **`files`** | tables | The files. |

### `[[game.download.step.files]]`

A file.

| Key | Value | What |
|---|---|---|
| **`name`** | text | Its path below the archive's folder. |
| `target` | text | Its path in the data folder. Without it, the same. |
| **`size`** | whole number | In bytes. |

### `[[game.download.step]]`, `do = "place-folder"`

Takes a whole folder in its own layout.

| Key | Value | What |
|---|---|---|
| **`folder`** | text | The folder in the archive. For a file alone (fetch's target), the working folder's name. |
| `only` | text | In a .tar.gz: this part of it alone, the folder's name included. |
| **`size`** | whole number | Its files' bytes in all, without those of fetch-file. |

### `[[game.download.step]]`, `do = "fetch-file"`

Downloads one more file beside a folder's. Up to seven of them.

| Key | Value | What |
|---|---|---|
| **`url`** | text | Its address. |
| **`size`** | whole number | In bytes. |
| **`sha256`** | text | Its SHA-256. |
| **`target`** | text | Its path in the data folder. |

### `[game.settings]`

The rows of the game's settings page beyond the ones every game has, and what holds for its picture.

| Key | Value | What |
|---|---|---|
| `sizes` | numbers | The only resolutions it has, of those Pinedra Collection offers (config.c, RES). Without it, all. |
| `low-resolution` | true or false | The game's own picture has 240 lines or fewer, so nothing is lost at 640 x 240. |
| `fixed-sizes` | true or false | Its engine takes those sizes and no other, so the window is not made smaller for a TV's visible area: the driver scales the picture. |
| `paced` | true or false | Its logic takes one step a picture, so the page has no Vertical sync and no Frame rate row. |
| `analog-video-only` | true or false | The game draws through its core and not through Pinedra's driver: of the page's video settings only Analog video reaches it. |
| `vsync` | `"on"`, `"game"` | Vertical sync without a choice of the player's.<br>on: for every new title<br>game: the engine decides. Older titles only: launcher/settings.sh lists them too |
| `row` | text | The row after the common ones: the id of a setting below, or of a row of config.c: mips (Mipmaps), dl (Auto download), bios (NAOMI BIOS). Without it, Textures. "none" where no texture is mipmapped or converted. |
| `vr2-rows` | texts | The same on the vr2 core, two at most. Without it, none. |
| `setting` | tables | A row that only this title has. run.sh or the port reads the chosen value. |
| `window-size` | table | The engine's configuration file that keeps the window's size, and its keys there: width and height, a mode number, or both. |

### `[[game.settings.setting]]`

A row that only this title has. run.sh or the port reads the chosen value.

| Key | Value | What |
|---|---|---|
| **`id`** | text | Its name in config.c: "donut-crt" is SET_DONUT_CRT. |
| **`key`** | text | Its key in the settings file. |
| **`label`** | text | The row's name. |
| **`help`** | text | What the page says about it. |
| `options` | tables | The choices, the default first. A row without any is a button. |

### `[[game.settings.setting.options]]`

A choice.

| Key | Value | What |
|---|---|---|
| **`value`** | text | As the settings file has it. |
| **`label`** | text | As the row shows it. |

### `[game.settings.window-size]`

The engine's configuration file that keeps the window's size, and its keys there: width and height, a mode number, or both.

| Key | Value | What |
|---|---|---|
| **`files`** | texts | The file, and the same file of the data's second edition, such as the demo. |
| **`format`** | `"cvar"`, `"ini"`, `"yaml"` | The file's lines.<br>cvar: name "value", as the Quakes write it<br>ini: name=value<br>yaml: name: value. "block.name" is the name below "block:". Only a value that is there is changed |
| `command` | `"set"`, `"seta"` | With cvar: the word before a line that is added. |
| `width` | text | The width's key. |
| `height` | text | The height's key. Without width: the width is that of the mode with this height. |
| `mode` | text | The key that holds a number of the modes. |
| `mode-group` | text | With groups in the window-modes: the key that holds the group's number. |
| `modes` | text | The id of the package's window-modes. |

### `[game.artwork]`

The game's tile, 4:3: at least one of the two.

| Key | Value | What |
|---|---|---|
| `picture` | tables | Made from the game's own files. Several are tried in their order. |
| `thumbnail` | table | Downloaded once, for a game whose own files give no picture. Usually libretro-thumbnails' title screen. |

### `[[game.artwork.picture]]`

One way to make the tile.

| Key | Value | What |
|---|---|---|
| `method` | `"overlay"`, `"first-found"`, `"duke3d"` | What the layers are.<br>overlay: drawn over each other<br>first-found: the first that can be read is the picture<br>duke3d: the one layer names Duke Nukem 3D's archive, whose tiles make the picture |
| **`layer`** | tables | Its images. |

### `[[game.artwork.picture.layer]]`

An image.

| Key | Value | What |
|---|---|---|
| `archive` | text | The archive or disc folder it is in. Without it, the entry is a file. |
| `entry` | text | The file or the archive's entry. Left out only with method = "duke3d". |
| `format` | one of the names listed | The image's format.<br>picture: told by its first bytes: PNG, JPEG, GIF, BMP, PCX, TGA, PVR, LMP and others<br>doom: a Doom picture<br>doom-logo: a Doom picture, see-through where it has no pixels<br>raw320: 320 x 200 bytes (Heretic, Hexen)<br>glexcess: GLExcess's .raw<br>abuse: Abuse's .spe<br>darkforces-wait: Dark Forces' WAIT.BM |
| `palette` | text | The entry that holds its palette. |
| `palette-archive` | text | The palette's archive. Without it, the layer's. |
| `crop` | numbers | The part of the image that is used: left, top, right, bottom, each from 0 to 1. Without it, the whole. |
| `place` | numbers | The part of the tile it goes into: left, top, right, bottom, each from 0 to 1. Without it, the whole. |
| `fit` | `"stretch"`, `"cover"`, `"contain"`, `"tile"` | How it fills its place.<br>stretch: to the place's shape<br>cover: fills the place, cut where it is too long<br>contain: whole, with borders<br>tile: repeated, two across, darkened |
| `dim` | true or false | Darkened to half, as a backdrop. |

### `[game.artwork.thumbnail]`

Downloaded once, for a game whose own files give no picture. Usually libretro-thumbnails' title screen.

| Key | Value | What |
|---|---|---|
| **`url`** | text | Its address. |
| `crop` | numbers | The part of the image that is used: left, top, right, bottom, each from 0 to 1. Without it, the whole. |
| `place` | numbers | The part of the tile it goes into: left, top, right, bottom, each from 0 to 1. Without it, the whole. |
| `fit` | `"stretch"`, `"cover"`, `"contain"`, `"tile"` | How it fills its place.<br>stretch: to the place's shape<br>cover: fills the place, cut where it is too long<br>contain: whole, with borders<br>tile: repeated, two across, darkened |
| `dim` | true or false | Darkened to half, as a backdrop. |

### `[game.music]`

What the Music Player plays from the installed files.

| Key | Value | What |
|---|---|---|
| `folders` | texts | Folders with the game's own music that the page offers. |
| `sources` | tables | Where the music is. |
| `tracks-ordered` | true or false | The tracks come first, in this order. Else the files' order stays. |
| `tracks-only` | true or false | Only the tracks are shown: the files hold sounds too. |
| `tracks` | tables | Titles, for files that only have a number or a short name. |
| `unreadable` | text | The game's name in the guide's list of those whose music cannot be played, all of it or one version's. |

### `[[game.music.sources]]`

A place.

| Key | Value | What |
|---|---|---|
| **`format`** | one of the names listed | How it is kept.<br>folder: Ogg, MP3 and WAV files<br>zip-folder: a folder's zip archives, their music/<br>adx: a disc folder's ADX files<br>afs: a CRI AFS archive of ADX pieces<br>doom-wad: a Doom WAD<br>heretic-wad: a Heretic WAD<br>hexen-wad: a Hexen WAD<br>duke3d-grp: Duke Nukem 3D's GRP<br>darkforces-gob: Dark Forces' GOB<br>blood-rff: Blood's RFF<br>gamemaker: a GameMaker data file<br>godot: a Godot .pck<br>organya: a folder of Cave Story's songs<br>mdk: MDK's .SNI files<br>pcm: a folder's .pcm files: sound without a header, 16-bit stereo, at the rate below<br>touhou7: thbgm.dat, with th07.dat behind a +<br>tyrian: played by the port's own music program<br>homeworld: played by the port's own music program<br>naomi-disc: played by the port's own music program |
| **`at`** | text | The folder or file. "A+B": A's music, with what is missing taken from B. |
| `in-program` | true or false | The place is in the program's folder, not in the data folder: music that comes with the program. |
| `rate` | whole number | With pcm, and needed there: the sample rate in Hz. |

### `[[game.music.tracks]]`

A piece.

| Key | Value | What |
|---|---|---|
| **`file`** | text | The file's, entry's or lump's name without its ending, in any case. |
| **`title`** | text | Its title. |

### `[game.catalogue]`

The game's row in ports/README.md. Its id and folder are filled in.

| Key | Value | What |
|---|---|---|
| `name` | text | Without it, the title. |
| `linked` | true or false | The name links to the port's folder. |
| **`description`** | text | The engine or port with its version. Markdown. |
| **`prerequisites`** | text | Where the data comes from. Markdown. |

### `[documents]`

The package's parts of release/README.md (the guide) and NOTICE.md. The Markdown texts keep their line breaks.

| Key | Value | What |
|---|---|---|
| `guide-entry` | text | Its item in the guide's list of games. Left out where another package's item names it too. |
| `guide` | text | Its paragraph in the guide: the exact files a player needs, the versions that work and those that don't. |
| `notice-data` | text | NOTICE.md's item on game data that is downloaded for the player. |
| `notice` | tables | Rows of NOTICE.md's tables. |

### `[[documents.notice]]`

A row.

| Key | Value | What |
|---|---|---|
| **`table`** | `"engine"`, `"port"` | Which table.<br>engine: software built in this repository<br>port: a port its author releases |
| **`for`** | text | The games it is about. |
| **`work`** | text | The software, with its version. |
| **`from`** | text | Where it comes from. |
| **`licence`** | text | Its licence. |

<!-- /keys -->
