# The titles' entries

Everything Pinedra Collection and the documents say about a title is in its folder, `ports/NAME/`, beside its recipe. A
new title is one new folder: no file that other titles share changes, so two new titles never meet in a merge. The schema
and the documents for these files are here.

`tools/titles.py` reads every `ports/NAME/port.toml`. `build.sh`, `ports/config/build.sh` and the host tests run it by themselves; what
it makes for them (`ports/config/gen/`, `ports/launcher/cores.txt`, `ports/launcher/shared.txt`) is not in Git. It needs
Python 3.11. Titles that share a data folder are one folder, as `doom` with Doom II, Plutonia and TNT.

| File | What |
|---|---|
| `port.toml` | The title. The one file each needs |
| `install_code.inc` | C: `static int NAME(const char *path)`, a look into a file that `check = "NAME"` asks for |
| `art_containers.inc`, `art_container_dispatch.inc` | C, for `art.c`, `arc_entry`: a reader for a file format of the game's own, and the `else if` that knows the format by its first bytes |
| `art_test.inc` | C, for `tests/artfmt.c`, `main`: a block that makes a file of that format and checks the picture out of it |
| `*_test.sh` | Its tests |

Another `.inc` file is an error.

## port.toml

[GUIDE.md](GUIDE.md) shows how to write one, step by step, and lists every key.

`port.schema.json` describes every key. An editor with a TOML language server (VS Code: Even Better TOML) reads it by
the file's first line, shows the descriptions and marks mistakes. `tools/titles.py` refuses a key it does not know too.

```
id                                  the package: one folder below /media/fat/pinedra
programs, shares                    its processes, the folders it shares with other packages
[port]                              authors, repo, engine, how it gets onto the MiSTer
[[window-modes]]                    an engine's numbered window sizes
[[game]]                            one tile in Pinedra Collection
                                    id, title, platform, categories, developers, publishers,
                                    year, blurb, expands, size-mb, cores
  [[game.source]]                   the pages its credits are from
  [game.data]                       the files that show it is installed
  [game.install]                    the player's own files: which copy, which files to copy
    [[game.install.file]]           a file: how it is known, which versions, where it goes
    [[game.install.step]]           what is done, in order
  [[game.download]]                 Get the game, Get the demo
    [[game.download.step]]          what is done, in order
  [game.settings]                   the sizes it has, rows of its own
    [[game.settings.setting]]
    [game.settings.window-size]     its configuration file
  [[game.artwork.picture]]          the tile, made from the game's files
    [[game.artwork.picture.layer]]
  [game.artwork.thumbnail]          or downloaded
  [game.music]                      where the music is, the pieces' titles
  [game.catalogue]                  its row in ports/README.md
[documents]                         its parts of the player's guide and NOTICE.md
  [[documents.notice]]
```

Every file names the core attributes, empty where they are not known (`[]`, or `""` for the year and the blurb): the
port's `authors` and `repo`, a game's `title`, `platform`, `developers`, `publishers`, `year` and `blurb`. `authors` has
at least one name. Every game has a category (`categories`) and a picture for its tile (`artwork`). Any other key is left out where a title has no use for it.

A small one, with a file of the player's:

```toml
#:schema ../config/ports/port.schema.json
id = "mygame"
programs = ["mygame"]

[port]
authors = ["somebody"]
repo = ["https://github.com/somebody/mygame-mister"]
installed-file = "mygame"

[[game]]
title = "My Game"
platform = ["PC"]
categories = ["Platformers"]
developers = ["A Studio"]
publishers = ["A Publisher"]
year = 1997
blurb = """
A Studio's 1997 platformer. The D-pad moves, A jumps. It needs mygame.dat from your own copy. somebody's port:
https://github.com/somebody/mygame-mister
"""
size-mb = 40

[game.data]
missing-msg = "mygame.dat from your copy"
editions = [{ edition = "Full game", file = "mygame.dat" }]

[game.install]
source = "gog-installed"
prerequisites = "My Game is on GOG. Version 1.1 works."
prerequisites-short = "mygame.dat (12,345,678 bytes)"

[[game.install.file]]
match = "mygame.dat"
required = true
case = "lower"
releases = [{ size = 12345678 }]

[[game.install.step]]
do = "place-files"

[[game.artwork.picture]]
[[game.artwork.picture.layer]]
archive = "mygame.dat"
entry = "title.pcx"

[game.catalogue]
linked = true
description = "[somebody's port](https://github.com/somebody/mygame-mister) 1.0"
prerequisites = "your copy (GOG)"

[documents]
guide-entry = """
- My Game (somebody's port)
"""
guide = """
My Game needs `mygame.dat` (12,345,678 bytes) of version 1.1.
"""

[[documents.notice]]
table = "port"
for = "My Game"
work = "somebody's port 1.0"
from = "github.com/somebody/mygame-mister"
licence = "MIT"
```

- Titles are sorted by their id, in the grid and in the documents.
- A game's `id` is left out where it is the package's.
- Vertical sync is on for a new title without an entry.
- The files' names in the C code (`static const rule MYGAME[]`) are the game's id. Where a test needs a checksum of its
  own, it defines `MYGAME_SHA256` (`donutdodo/install_test.sh`).
- A setting's `id` is its number in `config.c`: `my-row` is `SET_MY_ROW`.

## The documents

A new title leaves `ports/README.md`, `NOTICE.md` and `release/README.md` as they are. `tools/titles.py docs` renews the
parts between their `titles:` marks, which happens for a release, with its changelog. `tools/titles.py check-docs` says
whether that was done; the CI asks it for a tag.

## Tests

`install_test.sh`, and any other `*_test.sh`: `tests/run.sh` finds them. Run one by itself after `tools/titles.py`:

```sh
tools/titles.py && bash ports/donutdodo/install_test.sh
```
