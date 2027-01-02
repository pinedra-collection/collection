#!/usr/bin/env python3
"""titles.py - makes what the build and the documents need out of the titles' ports/ID/port.toml
(ports/config/ports: port.schema.json describes it, README.md the files beside it).

    tools/titles.py              what the build reads, none of it in Git: ports/config/gen/*.inc (the C tables' rows),
                                 ports/launcher/cores.txt and ports/launcher/shared.txt.
                                 build.sh, ports/config/build.sh and the host tests run it
    tools/titles.py docs         the titles' parts of the documents, in place (for a release): ports/README.md,
                                 NOTICE.md and release/README.md, between their "titles:" marks
    tools/titles.py check-docs   whether the documents are as "docs" would make them (the CI, for a tag)
    tools/titles.py keys         the list of every key in ports/config/ports/GUIDE.md, from port.schema.json
    tools/titles.py check-keys   whether it is as "keys" would make it (the host tests)

Python 3.11 or later, nothing else. A key nobody reads and a value of the wrong kind are errors, so a misspelt key does
not pass even without a check against port.schema.json.
"""
import copy
import json
import re
import sys
import textwrap
import unicodedata
from pathlib import Path

try:
    import tomllib
except ImportError:
    sys.exit('titles.py: it needs Python 3.11 or later, this is %d.%d' % sys.version_info[:2])

ROOT = Path(__file__).resolve().parent.parent
PORTS = ROOT / 'ports'
TITLES = ROOT / 'ports/config/ports'        # the schema and its documents
GEN = ROOT / 'ports/config/gen'
LAUNCHER = ROOT / 'ports/launcher'
DOCUMENTS = ('ports/README.md', 'NOTICE.md', 'release/README.md')

# C code of a title's own, beside its port.toml, and the file in gen/ it goes into
CODE = {'install_code': 'install_rules', 'art_containers': 'art_containers',
        'art_container_dispatch': 'art_container_dispatch', 'art_test': 'art_test'}
# the files in gen/: there even when empty, because the sources include them
TABLES = ('games core_names core_files descs systems categories porters settings resolutions own_setting vr2_settings flags vsync_game '
          'download_notes install_rules install_games install_checks install_folder_checks install_cds install_downloads install_sizes install_setup_folders '
          'art_containers art_container_dispatch art_recipes art_thumbs art_test music_sources music_names '
          'music_tables gamecfg_defs gamecfg').split()

CORE_FILES = {'gl': None, 'es2': 'es2core/Pinedra ES2', 'vr2': 'vr2core/Pinedra SPEC VR2',
              'hornet': 'hornetcore/Pinedra Hornet', 'hng64': 'hng64core/Pinedra HyperNG64'}
# MiSTer keeps this many bytes of a core's name (/tmp/CORENAME). The daemon finds no game by one that was cut
CORE_NAME = 31
# the Games page's menu, System: the platforms by their first word or whole name, anything else is SYS_OTHER
SYSTEMS = {'Arcade': 'SYS_ARCADE', 'Dreamcast': 'SYS_DREAMCAST', 'PC': 'SYS_PC', 'GameCube': 'SYS_GAMECUBE',
           'Nintendo 64': 'SYS_N64', 'PlayStation 2': 'SYS_PS2', 'PSP': 'SYS_PSP'}
# ... and Category: what categories may name, in the menu's order (config.c, CAT_FPS and on)
CATEGORIES = {'First-person shooters': 'CAT_FPS', "Shoot 'em ups": 'CAT_SHMUP', 'Lightgun': 'CAT_LIGHTGUN',
              'Fighting': 'CAT_FIGHTING', 'Platformers': 'CAT_PLATFORM', 'Action & adventure': 'CAT_ACTION',
              'Racing, flying & sports': 'CAT_RACING', 'Strategy & simulation': 'CAT_STRATEGY',
              'Puzzle & skill': 'CAT_PUZZLE', 'Arcade': 'CAT_ARCADE', 'Doujin': 'CAT_DOUJIN', 'Demos': 'CAT_DEMO'}
COMMON_SETTINGS = ('none', 'mips', 'dl', 'bios')
SOURCES = {'copy-only': -1, 'pc': 0, 'gog-setup': 1, 'gog-installed': 2, 'itch': 3}
LAYERS = {'picture': 'K_PIC', 'doom': 'K_DOOMPIC', 'doom-logo': 'K_DOOMLOGO', 'raw320': 'K_RAW320',
          'glexcess': 'K_GLXS', 'abuse': 'K_ABUSE', 'darkforces-wait': 'K_DF_WAIT'}
METHODS = {'overlay': 'SP_NONE', 'first-found': 'SP_FIRST', 'duke3d': 'SP_DUKE'}
FITS = {'stretch': 'FIT_STRETCH', 'cover': 'FIT_COVER', 'contain': 'FIT_CONTAIN', 'tile': 'FIT_TILE'}
MUSIC = {'folder': 'd', 'zip-folder': 'z', 'adx': 'a', 'afs': 'afs', 'doom-wad': 'wd', 'heretic-wad': 'wh',
         'hexen-wad': 'wx', 'duke3d-grp': 'g', 'darkforces-gob': 'gob', 'blood-rff': 'rff',
         'gamemaker': 'gm', 'godot': 'pck', 'organya': 'org', 'mdk': 'sni', 'pcm': 'pcm', 'touhou7': 'th7', 'tyrian': 't', 'homeworld': 'hw', 'naomi-disc': 'i'}


class Mistake(Exception):
    pass


# ---- reading ------------------------------------------------------------------------------------

class Table:
    """a table of the file: its values are taken by key, and done() refuses what is left"""
    KINDS = {str: 'a text', int: 'a whole number', bool: 'true or false', list: 'an array', dict: 'a table'}

    def __init__(self, values, where, path=''):
        self.values, self.where, self.path = values, where, path

    def fail(self, text):
        raise Mistake('%s: %s%s' % (self.where, self.path + ': ' if self.path else '', text))

    def get(self, key, kind=str, default=None):
        if key not in self.values:
            return default
        value = self.values.pop(key)
        if type(value) is not kind:
            self.fail('%s is not %s' % (key, self.KINDS[kind]))
        if value in ('', [], {}):
            self.fail('%s is empty: leave it out' % key)
        return value

    def need(self, key, kind=str):
        if key not in self.values:
            self.fail('no %s' % key)
        return self.get(key, kind)

    def flag(self, key):
        return self.get(key, bool, False)

    def core(self, key, *kinds):
        """a value every title names, empty where it is not known"""
        if key not in self.values:
            self.fail('no %s: where it is not known, %s' % (key, '[]' if list in kinds else '""'))
        if self.values[key] in ('', []) and type(self.values[key]) in kinds + (str,) * (list not in kinds):
            return self.values.pop(key)
        return self.list(key) if list in kinds else self.get(key, *kinds)

    def pick(self, key, choices, default=None):
        """a text looked up in CHOICES"""
        value = self.need(key) if default is None else self.get(key, str, default)
        if value not in choices:
            self.fail('%s = "%s" is none of: %s' % (key, value, ', '.join(filter(None, choices))))
        return choices[value]

    def list(self, key, kind=str):
        values = self.get(key, list, [])
        if not all(type(v) is kind for v in values):
            self.fail('%s holds something that is not %s' % (key, self.KINDS[kind]))
        return values

    def prose(self, key, needed=True):
        """a text on one line"""
        value = self.need(key) if needed else self.get(key)
        return value and ' '.join(value.split())

    def table(self, key, needed=True):
        value = self.need(key, dict) if needed else self.get(key, dict)
        return value and Table(value, self.where, self.below(key))

    def tables(self, key):
        return [Table(v, self.where, '%s %d' % (self.below(key), i + 1)) for i, v in enumerate(self.list(key, dict))]

    def below(self, key):
        return self.path + '.' + key if self.path else key

    def done(self):
        if self.values:
            self.fail('%s is no key here' % next(iter(self.values)))


def read(path, where):
    try:
        return Table(tomllib.loads(path.read_text(encoding='utf-8')), where)
    except (tomllib.TOMLDecodeError, UnicodeDecodeError) as e:
        raise Mistake('%s: %s' % (where, e))


# ---- writing C ----------------------------------------------------------------------------------

def c(value):
    """a string literal, or NULL"""
    if value is None:
        return 'NULL'
    return '"%s"' % value.replace('\\', '\\\\').replace('"', '\\"')


def c_long(value, indent):
    """a long text as literals one below the other"""
    parts = textwrap.wrap(value, 100, break_long_words=False, break_on_hyphens=False, drop_whitespace=True)
    parts = [p + ' ' for p in parts[:-1]] + parts[-1:]
    return ('\n' + ' ' * indent).join(c(p) for p in parts)


def c_list(values):
    return '{ %s }' % ', '.join(values)


def c_id(name):
    return name.upper().replace('-', '_')


def c_box(node, key):
    """a part of a picture: left, top, right, bottom"""
    box = node.get(key, list)
    if box is None:
        return 'WHOLE'
    if len(box) != 4 or not all(type(v) in (int, float) and 0 <= v <= 1 for v in box):
        node.fail('%s is not four numbers from 0 to 1' % key)
    return c_list('%sf' % float(v) for v in box)


class Output:
    def __init__(self):
        self.tables = {t: [] for t in TABLES}
        self.cores, self.shared, self.vsync = [], [], []
        self.blocks = {k: [] for k in ('catalogue', 'notice_engine', 'notice_port', 'notice_data', 'guide_list',
                                       'guide')}
        self.names = {k: [] for k in ('get_demo', 'get_game', 'no_music')}

    def row(self, table, text):
        self.tables[table].append(text)


# ---- a package ----------------------------------------------------------------------------------

class Package:
    def __init__(self, folder):
        self.folder, self.where = folder, 'ports/%s/port.toml' % folder.name
        for f in sorted(folder.glob('*.inc')):
            if f.stem not in CODE:
                raise Mistake('ports/%s/%s: not a file this script knows' % (folder.name, f.name))
        self.node = read(folder / 'port.toml', self.where)
        self.id = self.node.need('id')
        self.games = []
        for g in self.node.tables('game'):
            key = g.get('id', str, self.id)
            g.path = 'game "%s"' % key
            self.games.append((key, g))
        if not self.games:
            self.node.fail('no [[game]]')

    def write(self, out):
        port = self.node.table('port')
        self.installed = port.need('installed-file')
        self.own_main = port.flag('own-main')
        self.delivery = port.get('delivery', str, 'bundled')
        self.check_delivery(port)
        authors, engine = port.core('authors', list), port.get('engine')
        self.authors = authors
        if not engine and len(authors) != 1:
            port.fail('no engine: only one author can stand for it, as "AUTHOR\'s port"')
        self.port_name = engine or authors[0] + "'s port"
        port.core('repo', list)
        port.done()

        self.modes, self.mode_sizes, self.mode_groups = {}, {}, {}
        for n in self.node.tables('window-modes'):
            key = n.need('id')
            self.modes[key] = n.get('c-name', str, c_id(key) + '_MODES')
            shown = n.list('sizes')
            sizes = [c_list(s.split('x')) for s in shown]
            groups = n.list('groups', int)
            if groups and sum(groups) != len(sizes):
                n.fail('groups counts %d sizes of %d' % (sum(groups), len(sizes)))
            self.mode_sizes[key], self.mode_groups[key] = shown, len(groups)
            out.row('gamecfg_defs', 'static const short %s[][2] = {\n    %s\n};' % (
                self.modes[key], '\n    '.join(textwrap.wrap(', '.join(sizes) + ',', 110))))
            if groups:
                out.row('gamecfg_defs', 'static const short %s_FIRST[] = %s;' % (
                    self.modes[key], c_list(str(sum(groups[:i])) for i in range(len(groups) + 1))))
            n.done()

        self.sizes, self.functions = {}, []
        for key, node in self.games:
            self.game(out, key, node)
            node.done()
        for f in self.functions:
            out.row('install_rules', f)
        for stem, table in CODE.items():
            path = self.folder / (stem + '.inc')
            if path.is_file():
                out.tables[table].append(('../%s/%s.inc' % (self.folder.name, stem),
                                          path.read_text(encoding='utf-8').rstrip('\n')))

        out.cores += ['#program ' + p for p in self.node.list('programs')]
        out.shared += [(folder, self.id) for folder in self.node.list('shares')]
        documents = self.node.table('documents', False)
        if documents:
            self.documents(out, documents)
        self.node.done()

    def check_delivery(self, port):
        build = self.folder / 'build.sh'
        if self.delivery not in ('bundled', 'download', 'setup'):
            port.fail('delivery = "%s"' % self.delivery)
        if build.is_file():
            text = build.read_text(encoding='utf-8')
            if not re.search(r'(?<![\w-])%s-mister\b' % re.escape(self.id), text):
                self.node.fail('id = "%s", but ports/%s/build.sh makes no %s-mister' % (self.id, self.folder.name, self.id))
            pinned = re.search(r'source\.txt|mvc2/fetch\.sh', text)
            if bool(pinned) != (self.delivery != 'bundled'):
                port.fail('delivery = "%s", but ports/%s/build.sh %s a pinned release' % (
                    self.delivery, self.folder.name, 'names' if pinned else 'does not name'))

    # ---- a game

    def game(self, out, key, g):
        name = g.need('title')
        systems = [SYSTEMS.get(p.split(' (')[0], 'SYS_OTHER') for p in g.core('platform', list)]
        out.row('systems', '    { %s, %s },' % (c(key), ' | '.join('1u << ' + v for v in dict.fromkeys(systems)) or '1u << SYS_OTHER'))
        categories = g.need('categories', list)
        for n in categories:
            if n not in CATEGORIES:
                g.fail('categories has "%s", which is none of: %s' % (n, '; '.join(CATEGORIES)))
        if not categories or len(set(categories)) != len(categories):
            g.fail('categories is empty or names one twice')
        out.row('categories', '    { %s, %s },' % (c(key), ' | '.join('1u << ' + CATEGORIES[n] for n in categories)))
        credits = {'developer': g.core('developers', list), 'publisher': g.core('publishers', list), 'year': g.core('year', int)}
        for n in g.tables('source'):
            for credit in n.need('reference', list):
                if not credits.get(credit):
                    n.fail('reference names "%s", which is %s' % (credit, 'empty' if credit in credits else 'none of: ' + ', '.join(credits)))
            if [n.get('url'), n.get('note')] == [None, None]:
                n.fail('no url, and no note that says why')
            n.done()
        for who in self.authors:
            # (Collection's letters are ASCII's: an accent is left out)
            plain = unicodedata.normalize('NFKD', who).encode('ascii', 'ignore').decode()
            out.row('porters', '    { %s, %s },' % (c(key), c(plain)))
        blurb = ' '.join(g.core('blurb', str).split())
        if blurb:
            out.row('descs', '    { %s,\n      %s },' % (c(key), c_long(blurb, 6)))
        self.core(out, key, name, g)

        music = g.table('music', False)
        data = g.table('data')
        editions = data.tables('editions')
        kinds = [e.need('edition') for e in editions]
        if not editions:
            data.fail('no editions')
        install = g.table('install', False)
        self.editions = None
        if data.flag('side-by-side'):
            # (each is known by its files' rules, not by one file)
            self.editions = [e.need('id') for e in editions]
            if not install or len(set(self.editions)) < len(editions):
                data.fail('side-by-side needs [game.install] and an id of its own for each edition')
            files = self.edition_files(install)
        else:
            files = [e.get('file') for e in editions]
        built_in = data.flag('built-in')
        if built_in:
            if self.own_main or self.delivery != 'bundled' or files != [None]:
                data.fail('built-in data needs a bundled program and one edition without a file')
            if install or 'download' in g.values:
                data.fail('built-in data goes without [game.install] and [[game.download]]')
        elif not self.own_main and None in files:
            data.fail('an edition without file')
        folders = ','.join(music.list('folders')) if music else ''
        out.row('games', '    { %s,\n      %s, %s, %s,\n      %s, %s, %s },' % (
            ', '.join(c(v) for v in (key, name, self.id, self.script(key), self.installed, self.port_name)),
            c_list([c(f) for f in files if f] or ['NULL']), c_list(map(c, kinds)), c(data.get('size-of', str, '')),
            c('' if built_in else data.need('missing-msg')), c(g.get('expands')), c(folders or None)))
        for n in editions + [data]:
            n.done()

        size = g.get('size-mb', int)
        if size:
            out.row('install_sizes', '        { %s, %s },' % (c(key), size))
        flags = []
        if install:
            flags += ['GF_PREPARE'] if self.install(out, key, install) else []
            install.done()
        for i, n in enumerate(g.tables('download')):
            self.download(out, key, name, i, n)
            n.done()
        settings = g.table('settings', False)
        if settings:
            flags += self.settings(out, key, settings)
            settings.done()
        if flags:
            out.row('flags', '    { %s, %s },' % (c(key), ' | '.join(flags)))
        artwork = g.table('artwork', False)
        if not artwork:
            g.fail('no picture for its tile: [[game.artwork.picture]] or [game.artwork.thumbnail]')
        self.artwork(out, key, artwork)
        artwork.done()
        if music:
            self.music(out, key, music)
            music.done()

        n = g.table('catalogue')
        shown = n.get('name', str, name)
        if n.flag('linked'):
            shown = '[%s](%s/)' % (shown, self.folder.name)
        out.blocks['catalogue'].append('| %s (`%s`) | `%s` | %s | %s |\n' % (
            shown, key, self.folder.name, n.prose('description'), n.prose('prerequisites')))
        n.done()

    def script(self, key):
        """what starts a game: run.sh, the game's own ID.sh, or the port's main"""
        return 'main' if self.own_main else 'run' if key == self.id else key

    def core(self, out, key, name, g):
        cores = g.tables('cores') or [Table({}, g.where, g.path)]
        for i, n in enumerate(cores):
            core, file = n.get('name', str, 'p_' + name), n.pick('gpu', CORE_FILES, 'gl')
            if len(core.encode()) > CORE_NAME:
                n.fail('the core\'s name "%s" has %d characters, MiSTer keeps %d: give cores a shorter name' % (
                    core, len(core.encode()), CORE_NAME))
            if i == 0 and core != 'p_' + name:
                out.row('core_names', '    { %s, %s },' % (c(key), c(core)))
            line = '%s|%s|%s' % (core, self.id, self.script(key))
            if file:
                line += '|pinedra/' + file
                out.row('core_files', '    { %s, %s },' % (c(key), c(file)))
                out.shared.append((file.split('/')[0], self.id))
            out.cores.append(line)
            n.done()

    # ---- its installation

    @staticmethod
    def steps(node, order, several=()):
        """the steps by name. They run in the order of ORDER, so they have to be written in it"""
        steps, last = {}, -1
        for s in node.tables('step'):
            name = s.need('do')
            if name not in order:
                s.fail('do = "%s" is none of: %s' % (name, ', '.join(order)))
            if order.index(name) < last or (name in steps and name not in several):
                s.fail('"%s" is out of order: %s' % (name, ', '.join(order)))
            last = order.index(name)
            steps.setdefault(name, []).append(s)
        return steps

    def install(self, out, key, node):
        source, setup = node.pick('source', SOURCES), node.get('setup-file')
        if setup and source != 1:
            node.fail('setup-file without source = "gog-setup"')
        rules = node.get('c-name', str, c_id(key))
        out.row('install_games', '    %s(%s, %s, %s,\n      %s,\n      %s),' % (
            'GS' if setup else 'G', c(key), rules, c(setup) if setup else source,
            c_long(node.prose('prerequisites'), 6), c_long(node.prose('prerequisites-short'), 6)))

        for n in node.tables('setup-folders'):
            if source != 1:
                n.fail('it goes with source = "gog-setup"')
            out.row('install_setup_folders', '    { %s, %s, %s },' % (c(key), c(n.need('holds')), c(n.need('in'))))
            n.done()
        files = self.files(node)
        if not files:
            node.fail('no [[game.install.file]]')
        rows, checks = [], []
        for i, f in enumerate(files):
            place = rules if len(files) == 1 else '&%s[%d]' % (rules, i)
            if 'folder-with' in f.values:
                function = self.function(f)
                if function:
                    out.row('install_folder_checks', '            if (r == %s && !%s)\n                continue;' % (place, function))
                needed = f.get('required')
                if needed and self.editions:
                    f.fail('required for a folder does not go with side-by-side')
                loose = f.list('loose')
                if loose:
                    out.row('install_rules', 'static const char *const %s_LOOSE_%d[] = %s;' % (
                        rules, i, c_list([c(name) for name in loose] + ['NULL'])))
                rows.append('{ NULL, %s, %s, %d, 0, PAK_ANY, %s, %s%s%s }' % (
                    c(needed), c(f.get('target-folder', str, '')), bool(needed), c(f.need('folder-with')),
                    c(f.get('folder', str, '')), self.edition(f),
                    ', .loose = %s_LOOSE_%d' % (rules, i) if loose else ''))
            else:
                rows.append(self.file(out, key, f, place, checks))
            f.done()
        out.row('install_rules', 'static const rule %s[] = {' % rules)
        for row in rows:
            out.row('install_rules', '    %s,' % row)
        out.row('install_rules', '};')

        # (files with the same check after one another are one condition)
        merged = []
        for place, check in checks:
            if merged and merged[-1][1] == check:
                merged[-1][0].append(place)
            else:
                merged.append(([place], check))
        for places, check in merged:
            which = ' || '.join('r == ' + p for p in places)
            # (a title's own function sees a file inside an archive too, by its name)
            unread = check[1] if check[0] else '(fl[i].inst >= 0 || %s)' % check[1]
            out.row('install_checks', '                if (%s && %s)\n                    continue;' % (
                '(%s)' % which if len(places) > 1 else which, unread))

        steps = self.steps(node, ('place-files', 'rip-cd-music', 'extract-cd-folders', 'prepare'))
        if 'place-files' not in steps:
            node.fail('no step "place-files"')
        for name in ('rip-cd-music', 'extract-cd-folders'):
            for n in steps.get(name, []):
                row = [c(key), c(n.need('cue')), c(n.need('image'))]
                if name == 'rip-cd-music':
                    row += [c(n.need('target-folder')), '\n      ' + c_long(n.prose('hint'), 6), 'NULL', 'NULL']
                else:
                    row += ['""', 'NULL', c(','.join(n.need('folders', list))), c(n.need('until'))]
                out.row('install_cds', '    { %s },' % ', '.join(row))
        if (self.folder / 'build.sh').is_file() and ('prepare' in steps) != (self.folder / 'prepare.sh').is_file():
            node.fail('the step "prepare" and ports/%s/prepare.sh go together: one is missing' % self.folder.name)
        for n in sum(steps.values(), []):
            n.done()
        return 'prepare' in steps

    @staticmethod
    def files(node):
        """the rules' tables: one for each name of a match, a folder in front of it put behind in and target-folder"""
        files = []
        for f in node.tables('file'):
            match = f.values.get('match')
            names = f.list('match') if type(match) is list else [match]
            if len(names) > 1:
                for key in ('target', 'releases'):
                    if key in f.values:
                        f.fail('%s is for one file, and match names several' % key)
            for name in names:
                one = Table(copy.deepcopy(f.values), f.where, f.path)
                if type(name) is str and 'folder-with' not in one.values:
                    folder, _, one.values['match'] = name.rpartition('/')
                    for key in ('in', 'target-folder') if folder else ():
                        one.values[key] = '/'.join(filter(None, [one.values.get(key), folder]))
                files.append(one)
        return files

    def edition_files(self, install):
        """a needed file of each edition, where it is installed"""
        found = {}
        for f in self.files(Table(copy.deepcopy(install.values), install.where, install.path)):
            v = f.values
            edition, name = v.get('edition'), v.get('target') or v.get('match') or ''
            if not (v.get('required') or v.get('complete')) or re.search(r'[*?[]', name):
                continue
            if 'target' not in v:
                name = {'upper': name.upper(), 'lower': name.lower()}.get(v.get('case'), name)
            if edition not in found or v.get('required') and not found[edition][0]:
                found[edition] = bool(v.get('required')), '/'.join(filter(None, [v.get('target-folder'), name]))
        for edition in self.editions:
            if edition not in found:
                install.fail('the edition "%s" has no file that is required or complete, by its whole name' % edition)
        return [found[e][1] for e in self.editions]

    def edition(self, f):
        """the end of a rule's row: the edition the file belongs to"""
        name, alone = f.get('edition'), f.flag('complete')
        if not self.editions:
            if name or alone:
                f.fail('edition and complete go with side-by-side in [game.data]')
            return ''
        if name not in self.editions:
            f.fail('its edition is none of: %s' % ', '.join(self.editions))
        return ', .edition = %d%s' % (self.editions.index(name) + 1, ', .alone = 1' if alone else '')

    def file(self, out, key, f, place, checks):
        """a rule's row; the looks into the file go to CHECKS"""
        releases = [(r, r.get('name'), r.need('size', int), r.get('sha256')) for r in f.tables('releases')]
        sizes = 'NULL'
        if releases:
            distinct = tuple(dict.fromkeys(r[2] for r in releases))
            if distinct not in self.sizes:
                self.sizes[distinct] = '%s_SIZES_%d' % (c_id(self.id), len(self.sizes) + 1)
                out.row('install_rules', 'static const long long %s[] = %s;' % (
                    self.sizes[distinct], c_list(['%dLL' % s for s in distinct] + ['0'])))
            sizes = self.sizes[distinct]
            sums = [r[3] for r in releases]
            if any(sums) and not all(sums):
                f.fail('a sha256 for some releases only')
            if any(sums):
                checks.append((place, (False, '!' + self.sums(out, key, releases, len(distinct) == len(releases)))))
            for r in releases:
                r[0].done()
        disc = f.get('psp-disc')
        if disc:
            checks.append((place, (False, '!psp_disc(fl[i].path, %s)' % c(disc))))
        disc = f.table('dreamcast-disc', False)
        if disc:
            checks.append((place, (False, '!dc_disc(fl[i].path, %s, %s)' % (c(disc.need('product')), c(disc.get('version', str, ''))))))
            disc.done()
        function = self.function(f)
        if function:
            checks.append((place, (True, '!' + function)))
        if f.flag('multi-disc'):
            checks.append((place, (False, 'tracks_taken(p, fl[i].path, parent, ddir)')))
        need, edition = f.flag('required'), self.edition(f)
        if need and '.alone' in edition:
            f.fail('required and complete exclude each other')
        first = [c(f.get('in', str, '')), c(f.need('match')), c(f.get('target-folder', str, '')), str(int(need)),
                 str(f.pick('case', {'keep': 0, 'lower': 1, 'upper': 2}, 'keep')),
                 f.pick('pak', {'': 'PAK_ANY', 'quake': 'PAK_Q1', 'quake2': 'PAK_Q2'}, ''), c(f.get('beside')), 'NULL']
        rest = [c(f.get('prefix')), c(f.get('holds')), sizes, c(f.get('target'))]
        return c_list(first + rest + (['1'] if f.flag('shared') else [])).removesuffix(' }') + edition + ' }'

    def function(self, f):
        """the call of the title's own look into a file"""
        name = f.get('check')
        if not name:
            return None
        code = self.folder / 'install_code.inc'
        if not code.is_file() or not re.search(r'^static int %s\(' % re.escape(name), code.read_text(encoding='utf-8'), re.M):
            f.fail('no static int %s(const char *path) in install_code.inc' % name)
        return '%s(fl[i].path)' % name

    def sums(self, out, key, releases, by_size):
        """the condition for a file's SHA-256: the one of its size, or any where several have the same size"""
        if not by_size:
            function = c_id(key).lower() + '_sum'
            tests = ' ||\n            '.join('!strncmp(sum, %s, 64)' % c(r[3]) for r in releases)
            self.functions.append('static int %s(const char *path)\n{\n    char sum[80] = "";\n'
                                  '    return file_sha256(path, sum) &&\n           (%s);\n}' % (function, tests))
            return '%s(fl[i].path)' % function
        names = []
        for i, (r, name, _, value) in enumerate(releases):
            if i and not name:
                r.fail('a second release with a sha256 needs a name')
            names.append('%s_%sSHA256' % (c_id(key), c_id(name) + '_' if i else ''))
            # (the tests give sums of their own)
            out.row('install_rules', '#ifndef %s\n#define %s %s\n#endif' % (names[-1], names[-1], c(value)))
        choice = names[0]
        for name, r in list(zip(names, releases))[:0:-1]:
            choice = 'fl[i].size == %d ? %s : %s' % (r[2], name, choice)
        return 'sha256_is(fl[i].path, %s)' % choice

    def download(self, out, game, name, i, node):
        key = node.get('id', str, game)
        if (i > 0) != (key != game):
            node.fail('id is for the second [[game.download]], and that needs one')
        kind = node.pick('kind', {'game': 1, 'demo': 0})
        if i == 0:
            out.names['get_game' if kind else 'get_demo'].append(name)
        note = node.prose('note', False)
        if note:
            out.row('download_notes', '    { %s,\n      %s },' % (c(key), c_long(note, 6)))

        steps = self.steps(node, ('run-port-setup', 'fetch', 'skip', 'unpack-inner', 'place-files', 'place-folder',
                                  'fetch-file'), ('fetch-file',))
        if 'run-port-setup' in steps:
            if self.delivery != 'setup' or len(steps) > 1:
                node.fail('"run-port-setup" is alone, and goes with delivery = "setup"')
            steps['run-port-setup'][0].done()
            return
        if 'fetch' not in steps or ('place-files' in steps) == ('place-folder' in steps):
            node.fail('its steps need "fetch", and "place-files" or "place-folder"')
        n = steps['fetch'][0]
        url, size, total, alone = n.need('url'), n.need('size', int), n.need('sha256'), n.get('target')
        host = re.sub(r'^www\.', '', url.split('/')[2]).replace('raw.githubusercontent.com', 'github.com')
        behind = steps['skip'][0].need('bytes', int) if 'skip' in steps else 0
        lha, first, second = None, None, None
        if 'unpack-inner' in steps:
            n = steps['unpack-inner'][0]
            packed, second = n.need('file'), n.get('second-half')
            if n.pick('format', {'zip': 0, 'lha': 1}):
                lha = packed
                if second:
                    n.fail('second-half is for a zip')
            else:
                first = packed

        extra, extra_size = [], 0
        for e in steps.get('fetch-file', []):
            bytes_ = e.need('size', int)
            extra.append('{ %s,\n          %s, %s, %s }' % (c(e.need('url')), c(e.need('sha256')), c(e.need('target')), bytes_))
            extra_size += bytes_
        extra.append('{ NULL, NULL, NULL, 0 }')
        listed, tree, part = [], 0, None
        if 'place-folder' in steps:
            n = steps['place-folder'][0]
            folder, part = n.need('folder'), n.get('only')
            tree = n.need('size', int) + extra_size
        else:
            n = steps['place-files'][0]
            if extra_size:
                n.fail('"fetch-file" goes with "place-folder"')
            folder = n.get('folder', str, '')
            for f in n.tables('files'):
                listed.append(c_list([c(f.need('name')), c(f.get('target')), str(f.need('size', int))]))
                f.done()
            if not listed:
                n.fail('no files')
        listed.append('{ NULL, NULL, 0 }')
        out.row('install_downloads', '    { %s,\n      %s, %s, %s, %s, %s,\n      { %s },\n'
                                     '      %s, %s, %s, %s, %s, %s, %s,\n      { %s }, %s },' % (
                                         c(key), c(url), c(host), c(total), c(folder), size,
                                         ',\n        '.join(listed), c(lha), behind, c(first), c(second), tree, kind,
                                         c(part), ',\n        '.join(extra), c(alone)))
        for n in sum(steps.values(), []):
            n.done()

    # ---- its page, its picture, its music

    def settings(self, out, key, node):
        rows = node.tables('setting')
        own = [s.values.get('id') for s in rows]

        def number(ref):
            if ref not in COMMON_SETTINGS and ref not in own:
                node.fail('"%s" is no setting of this game: %s' % (ref, ', '.join(list(COMMON_SETTINGS) + own)))
            return '-1' if ref == 'none' else 'SET_' + c_id(ref)

        sizes = node.list('sizes')
        if sizes:
            out.row('resolutions', '    { %s, %s },' % (c(key), c(' '.join(sizes))))
        flags = [name for name, on in (('GF_OWN_240', node.flag('low-resolution')), ('GF_PACED', node.flag('paced')),
                                    ('GF_FIXED', node.flag('fixed-sizes')), ('GF_ANALOG_ONLY', node.flag('analog-video-only'))) if on]
        if 'GF_FIXED' in flags and not sizes:
            node.fail('fixed-sizes without sizes')
        if node.pick('vsync', {'on': 0, 'game': 1}, 'on'):
            out.vsync.append(key)
        row, vr2 = node.get('row'), [number(r) for r in node.list('vr2-rows')]
        if row:
            out.row('own_setting', '    { %s, %s },' % (c(key), number(row)))
        if len(vr2) > 2:
            node.fail('vr2-rows has more than two')
        if vr2:
            out.row('vr2_settings', '    { %s, %s },' % (c(key), c_list((vr2 + ['-1'])[:2])))
        for s in rows:
            options = s.tables('options')
            # (a row without options is a button)
            values, labels = [o.need('value') for o in options] or [''], [o.need('label') for o in options] or ['']
            out.row('settings', '    SETTING(SET_%s, %s, %s,\n      %s,\n      %d, 0, %s, %s)' % (
                c_id(s.need('id')), c(s.need('label')), c(s.need('key')), c_long(s.prose('help'), 6),
                len(values), c_list(map(c, labels)), c_list(map(c, values))))
            for n in options + [s]:
                n.done()
        n = node.table('window-size', False)
        if n:
            files, kind = n.need('files', list), n.pick('format', {'cvar': 'CVAR', 'ini': 'INI', 'yaml': 'YAML'})
            command, modes, group = n.get('command'), n.get('modes'), n.get('mode-group')
            width, height, mode = n.get('width'), n.get('height'), n.get('mode')
            if modes and modes not in self.modes:
                n.fail('no [[window-modes]] with id = "%s"' % modes)
            table = self.modes[modes] if modes else 'NULL'
            if height and not width:
                heights = [s.split('x')[1] for s in self.mode_sizes.get(modes, [])]
                if mode or not heights or len(set(heights)) < len(heights):
                    n.fail('a height alone needs modes, each of another height, and no mode')
            if bool(group) != bool(modes and self.mode_groups[modes]) or group and not mode:
                n.fail('mode-group goes with mode, and with groups in the [[window-modes]]')
            out.row('gamecfg', '    { %s, %s, %s, %s, %s, %s, %s, %s, %s, 0, %s },' % (
                c(key), c_list(map(c, files)), kind, c(command + ' ' if command else ''), c(width),
                c(height), c(mode), table, 'N(%s)' % table if modes else '0',
                '%s, %s_FIRST, %d' % (c(group), table, self.mode_groups[modes]) if group else 'NULL, NULL, 0'))
            n.done()
        return flags

    @staticmethod
    def placement(n):
        """the end of a layer's row: the part used, its place, its fit"""
        fit = n.pick('fit', FITS, 'stretch') + (' | FIT_DIM' if n.flag('dim') else '')
        return '%s, %s, %s' % (c_box(n, 'crop'), c_box(n, 'place'), fit)

    def artwork(self, out, key, node):
        for p in node.tables('picture'):
            method, layers = p.pick('method', METHODS, 'overlay'), []
            for n in p.tables('layer'):
                archive = n.get('archive', str, '')
                if method == 'SP_DUKE':
                    layers.append('{ .arch = %s }' % c(archive))
                else:
                    layers.append('{ %s, %s, %s, %s, %s, %s }' % (
                        c(archive), c(n.need('entry')), n.pick('format', LAYERS, 'picture'), c(n.get('palette-archive')),
                        c(n.get('palette')), self.placement(n)))
                n.done()
            if not layers:
                p.fail('no layer')
            out.row('art_recipes', '    { %s, %s, { %s } },' % (c(key), method, ',\n        '.join(layers)))
            p.done()
        n = node.table('thumbnail', False)
        if n:
            out.row('art_thumbs', '        { %s, %s },' % (c(key), c(n.need('url'))))
            out.row('art_recipes', '    { %s, SP_NONE, { { "", %s, K_PIC, NULL, NULL, %s } } },' % (
                c(key + '@thumb'), c(key + '.png'), self.placement(n)))
            n.done()

    @staticmethod
    def music_format(n):
        kind = n.pick('format', MUSIC)
        if kind != 'pcm':
            return kind
        rate = n.need('rate', int)
        if not 8000 <= rate <= 48000:
            n.fail('rate = %d is not from 8000 to 48000' % rate)
        return 'pcm:%d' % rate

    def music_place(self, n):
        """a source's place: in the data folder, or with in-program in the program's folder ("@FOLDER/...")"""
        at = n.need('at')
        if not n.flag('in-program'):
            return at
        if '+' in at or '|' in at:
            n.fail('in-program takes one folder or file')
        return '@%s/%s' % (self.id, at)

    def music(self, out, key, node):
        sources = node.tables('sources')
        if sources:
            out.row('music_sources', '    { %s, %s },' % (
                c(key), c(';'.join('%s %s' % (self.music_format(n), self.music_place(n)) for n in sources))))
        tracks = node.tables('tracks')
        if tracks:
            rows = ['    { %s, %s },' % (c(t.need('file')), c(t.need('title'))) for t in tracks]
            out.row('music_names', 'static const mname N_%s[] = {\n%s\n    { NULL, NULL } };' % (
                c_id(key), '\n'.join(rows)))
            flags = [name for name, on in (('MN_ORDER', node.flag('tracks-ordered')), ('MN_ONLY', node.flag('tracks-only')))
                     if on]
            out.row('music_tables', '    { %s, N_%s, %s },' % (c(key), c_id(key), ' | '.join(flags) or '0'))
        for n in sources + tracks:
            n.done()
        unreadable = node.get('unreadable')
        if unreadable:
            out.names['no_music'].append(unreadable)

    def documents(self, out, node):
        for key, block in (('guide-entry', 'guide_list'), ('guide', 'guide'), ('notice-data', 'notice_data')):
            text = node.get(key)
            if text:
                out.blocks[block].append(text if text.endswith('\n') else text + '\n')     # one written on one line
        for n in node.tables('notice'):
            block = n.pick('table', {'engine': 'notice_engine', 'port': 'notice_port'})
            cells = [n.prose(key) for key in ('for', 'work', 'from', 'licence')]
            out.blocks[block].append('| %s |\n' % ' | '.join(cells))
            n.done()
        node.done()


# ---- all of them --------------------------------------------------------------------------------

def collect():
    packages = sorted((Package(f.parent) for f in PORTS.glob('*/port.toml')), key=lambda p: p.id)
    if not packages:
        raise Mistake('no titles in %s' % PORTS)
    seen, ids = {}, {}
    for p in packages:
        if p.id in ids:
            p.node.fail('the id "%s" is in %s too' % (p.id, ids[p.id]))
        ids[p.id] = p.where
        for key, g in p.games:
            if key in seen:
                g.fail('the game id "%s" is in %s too' % (key, seen[key]))
            seen[key] = p.where
    for p in packages:
        for key, g in p.games:
            base = g.values.get('expands')
            if base is not None and base not in seen:
                g.fail('expands = "%s", which is no game' % base)
    out = Output()
    for p in packages:
        p.write(out)
    for i in range(0, len(out.vsync), 8):
        out.tables['vsync_game'].append('    %s,' % ', '.join(map(c, out.vsync[i:i + 8])))
    return out


def put(path, text):
    """a file written only when it differs: a build does not see a new one for nothing"""
    data = text.encode('utf-8')
    if not path.is_file() or path.read_bytes() != data:
        path.parent.mkdir(parents=True, exist_ok=True)
        new = path.with_name(path.name + '.new')
        new.write_bytes(data)
        new.replace(path)


def build(out):
    for table, rows in out.tables.items():
        text = '/* made by tools/titles.py from ports/NAME/port.toml, not to be edited */\n'
        for row in rows:
            if isinstance(row, tuple):
                # (a compiler's message about a title's own code names its file)
                row = '#line 1 "%s"\n%s' % row
                row += '\n#line %d "gen/%s.inc"' % (text.count('\n') + row.count('\n') + 3, table)
            text += row + '\n'
        put(GEN / (table + '.inc'), text)
    cores = (LAUNCHER / 'cores.in.txt').read_text(encoding='utf-8')
    put(LAUNCHER / 'cores.txt', cores.replace('@titles@\n', ''.join(l + '\n' for l in out.cores)))
    folders = {}
    for folder, package in out.shared:
        if package not in folders.setdefault(folder, []):
            folders[folder].append(package)
    shared = (LAUNCHER / 'shared.in.txt').read_text(encoding='utf-8')
    put(LAUNCHER / 'shared.txt', shared + ''.join('%s %s\n' % (f, ' '.join(folders[f])) for f in sorted(folders)))


def block(out, kind, where):
    """a document's block for a mark: a kind of the titles' parts, or "names KEY", a sentence's list of games"""
    if kind.startswith('names ') and kind[6:] in out.names:
        names = out.names[kind[6:]]
        text = ' and '.join(filter(None, [', '.join(names[:-1]), names[-1]])) + '.' if names else '.'
        return '\n'.join(textwrap.wrap(text, 76, break_long_words=False, break_on_hyphens=False)) + '\n'
    if kind not in out.blocks:
        raise Mistake('%s: a mark for %s, which no title has' % (where, kind))
    return ('\n' if kind == 'guide' else '').join(out.blocks[kind])


def document(out, where, text):
    """a document with its blocks made anew. A table's mark stands above it: its first two lines, the head, stay"""
    made, kind, head = [], None, False
    for line in text.splitlines(True):
        mark = re.match(r'<!-- titles: (.*) -->$', line)
        if mark:
            if kind:
                raise Mistake('%s: a mark inside another' % where)
            kind = mark[1]
            head = kind in ('catalogue', 'notice_engine', 'notice_port')
            made.append(line if head else line + block(out, kind, where))
        elif line.startswith('<!-- /titles -->'):
            if not kind or head:
                raise Mistake('%s: an end without its mark or its table' % where)
            kind = None
            made.append(line)
        elif not kind or head:
            made.append(line)
            if head and line.startswith('|---'):
                head = False
                made.append(block(out, kind, where))
    if kind:
        raise Mistake('%s: a mark without its end' % where)
    return ''.join(made)


# ---- the guide's list of every key ---------------------------------------------------------------

def key_tables():
    """port.schema.json as Markdown: a heading and a list of keys for each table of a port.toml"""
    schema = json.loads((TITLES / 'port.schema.json').read_text(encoding='utf-8'))
    made = []

    def follow(node):
        return schema['definitions'][node['$ref'].split('/')[-1]] if '$ref' in node else node

    def cell(text):
        return re.sub(r'\n(?:- )?', '<br>', text.replace('|', '\\|').replace('*', '\\*'))

    def kind(node):
        if 'enum' in node:
            return 'one of the names listed' if len(node['enum']) > 4 else ', '.join('`"%s"`' % v for v in node['enum'])
        if 'anyOf' in node:
            return ' or '.join(kind(n) for n in node['anyOf'])
        if 'const' in node:
            return '`"%s"`' % node['const']
        if node['type'] == 'array':
            items = follow(node['items'])
            several = 'oneOf' in items or items.get('type') == 'object'
            return 'tables' if several else 'texts' if items.get('type') == 'string' else 'numbers'
        return {'string': 'text', 'integer': 'whole number', 'boolean': 'true or false', 'object': 'table'}[node['type']]

    def table(node, path, several):
        if 'oneOf' in node:
            for n in node['oneOf']:
                table(follow(n), path, several)
            return
        keys, do = node['properties'], node['properties'].get('do', {}).get('const')
        name = ('[[%s]]' if several else '[%s]') % path if path else ''
        made.append('### %s%s\n\n%s\n' % ('`%s`' % name if name else 'The top of the file',
                                          ', `do = "%s"`' % do if do else '',
                                          '' if not path else cell(node.get('description', '')) + '\n'))
        rows = [(k, follow(v), v) for k, v in keys.items() if k != 'do']
        if rows:
            made[-1] += '| Key | Value | What |\n|---|---|---|\n'
        for key, n, own in rows:
            shown = '**`%s`**' % key if key in node.get('required', []) else '`%s`' % key
            made[-1] += '| %s | %s | %s |\n' % (shown, kind(n), cell(
                own.get('description') or n.get('description') or follow(n.get('items', {})).get('description', '')))
        for key, n, _ in rows:
            below, items = path + '.' + key if path else key, follow(n.get('items', {}))
            if n.get('type') == 'object':
                table(n, below, False)
            elif 'oneOf' in items or items.get('type') == 'object':
                table(items, below, True)

    table(schema, '', False)
    return re.sub(r'\n{3,}', '\n\n', '\n'.join(made))


def keys(check):
    path = TITLES / 'GUIDE.md'
    text = path.read_text(encoding='utf-8')
    new, found = re.subn(r'(?<=<!-- keys -->\n).*?(?=<!-- /keys -->)', lambda _: '\n' + key_tables() + '\n', text, flags=re.S)
    if found != 1:
        raise Mistake('GUIDE.md: no place for the keys')
    if not check:
        put(path, new)
    elif new != text:
        raise Mistake("GUIDE.md: the keys are not port.schema.json's (tools/titles.py keys makes them)")


def main(arguments):
    if arguments not in ([], ['docs'], ['check-docs'], ['keys'], ['check-keys']):
        print(__doc__.strip())
        return 2
    try:
        if arguments in (['keys'], ['check-keys']):
            keys(arguments == ['check-keys'])
            return 0
        out = collect()
        if not arguments:
            build(out)
            return 0
        old = []
        for where in DOCUMENTS:
            path = ROOT / where
            text = path.read_bytes().decode('utf-8')
            new = document(out, where, text)
            if arguments == ['docs']:
                put(path, new)
            elif new != text:
                old.append(where)
        if old:
            raise Mistake("not as the titles' folders have it (tools/titles.py docs makes it): " + ' '.join(old))
    except Mistake as e:
        print('titles.py: %s' % e, file=sys.stderr)
        return 1
    return 0


if __name__ == '__main__':
    sys.exit(main(sys.argv[1:]))
