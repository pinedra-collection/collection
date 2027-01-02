/* install.c - Pinedra Collection's "Install game files" (install.h).
 *
 * The install folder may hold a game's files in any layout: a folder copied from a GOG or Steam
 * installation, the folders alone, a CD's files. Each game has rules: a file's name (any case),
 * the directory it sits in (its last path components: "baseq2", "baseq2/video"), a file that must
 * be beside it (Duke Nukem 3D's DUKE.RTS beside DUKE3D.GRP, Quake II's music/ beside baseq2/), what
 * a pak holds where two games share a folder's name (Dissolution of Eternity's and Ground Zero's
 * rogue/pak0.pak: Quake's has progs.dat, Quake II's pics/ and .wal textures; not a test for every
 * pak: Quake's pak1.pak has no progs.dat, Quake II's pak2.pak neither), and where it goes; or a
 * whole tree below a directory found by a file in it (Marvel vs. Capcom 2's ROM files unzipped: the
 * folder with epr-23085a.ic11). A file that is in the game's
 * directory already stays unless it is a truncated single-file edition. Files are moved, which on the
 * same card is a rename: no second copy, and done at once.
 *
 * A GOG setup file (setup_*.exe, its -N.bin parts beside it) counts as a folder of its own: the
 * files innoextract lists in it (innoextract -l --list-sizes, in Config's directory, built by
 * build.sh) go through the same rules, as if they lay below "<setup file>.contents/". A pak's
 * contents cannot be read there, so the setup file's other files decide: id1/pak0.pak makes it
 * Quake's, baseq2/pak0.pak Quake II's. Installing unpacks just the needed files (innoextract -I)
 * into install/.unpack, moves them, and removes the setup file. A setup file can hold a file once for
 * each of its languages (GOG's MDK: MISC/mdkfont.fti, the game's texts, six times). Both calls name a
 * default language (install_language, English without a choice), so that the listing's sizes and the
 * unpacked files are that language's where there is a choice, and the only one's where there is none.
 * Without it innoextract takes one by its own rule, which gave MDK's menus in Spanish. The listing
 * also shows the other languages' files (--collisions=rename: PATH@LANGUAGE), which go into no plan
 * but tell which languages a plan's files come in: the plan's `lang`, for a choice before installing. The progress is innoextract's own
 * (its progress bar, -p1, read from a pipe: "] 24.9%", and ' - "file"' for each file it writes):
 * the setup file is one compressed stream, so the files it skips cost time too, and the unpacked
 * bytes alone would stand still while it goes through them.
 *
 * A 7-Zip archive (.7z, 0.21.0: a Dreamcast disc's image comes so) is the same kind of folder,
 * listed and unpacked by 7-Zip's own 7zr (7-Zip's 7z format alone, built by build.sh): its files
 * unpacked into install/.unpack as it streams them (a disc's image is a solid block hundreds of MB
 * long), and the archive spent after the install as a setup file is. */
#define _GNU_SOURCE
#include <ctype.h>
#include <dirent.h>
#include <errno.h>
#include <fcntl.h>
#include <fnmatch.h>
#include <ftw.h>
#include <pthread.h>
#include <signal.h>
#include <spawn.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <sys/stat.h>
#include <sys/statvfs.h>
#include <sys/wait.h>
#include <time.h>
#include <unistd.h>

#include "install.h"
#include "tr1psx.h"

#define PATHLEN INST_PATH
/* the paths are joined into buffers of PATHLEN; a card's paths stay far below it */
#pragma GCC diagnostic ignored "-Wformat-truncation"

inst_progress iprog;

enum { PAK_ANY, PAK_Q1, PAK_Q2 };

/* the language taken where a setup file holds a file once per language (innoextract's names: GOG's
 * setup files call theirs en-US, de-DE, ...) */
static char gog_lang[12] = INST_LANGUAGE;

void install_language(const char *code)
{
    int ok = code && *code && strlen(code) < sizeof gog_lang;
    for (const char *c = code; ok && *c; c++)
        ok = isalnum((unsigned char)*c) || *c == '-';   /* it goes into a command line */
    snprintf(gog_lang, sizeof gog_lang, "%s", ok ? code : INST_LANGUAGE);
}

typedef struct {
    const char *anchor;     /* the directory it sits in, its last components; "" any */
    const char *pattern;    /* its name (fnmatch, any case) */
    const char *dest;       /* below the game's directory; "" the game's directory */
    int need;               /* needed for the full game */
    int lower;              /* installed under its name in lower case (2: in upper case) */
    int pak;                /* what the pak must hold */
    const char *beside;     /* a file that must be in the same directory ("../X": X beside the
                             * directory, in its parent); NULL none */
    /* a tree: every file below base/sub, where base is a directory holding `beside`, goes to
     * dest/ in its own layout; anchor and pattern are not used */
    const char *sub;
    const char *prefix;     /* before its installed name (GOG's 02.mp3 is OpenLara's 002.mp3); NULL none */
    const char *holds;      /* a pak of this name that holds this file is the rule's wherever it lies
                             * (the paks copied without their folder, or into one of another name);
                             * NULL: only by its directory. Not for a setup file's (not readable there) */
    const long long *sizes; /* the sizes the file may have, in bytes, 0 at their end; NULL any (a file
                             * of the name that is another release's than the engine plays: RS) */
    const char *as;         /* the name it is installed under (RA); NULL: its own, by `lower`. For a file
                             * its engine opens by one spelling alone, which a drive that tells the cases
                             * apart needs */
    int shared;             /* a file more than one game takes (RC): copied, so that the install folder's
                             * stays for the next of them */
    int edition;            /* the edition it belongs to, of those that lie side by side, from 1; 0 the game has none */
    int alone;              /* this file is the whole edition */
    const char *const *loose;   /* a tree whose marker lies in the install folder itself, which other games share: only
                             * these files and folders there are taken, NULL at their end; NULL: such a tree is not
                             * taken at all */
} rule;

typedef struct {
    const char *game;
    const rule *r;
    int n;
    const char *sold;       /* where it is sold */
    const char *folder;     /* what to copy from the installed game */
    int gog;                /* GOG sells it: its setup file as it is is the first way; -1 no PC game; 2 GOG
                             * sells it, and the way is the installed game's folder alone (its files are a
                             * small part of a large setup file); 3 itch.io's download, unpacked */
    const char *setup;      /* GOG's setup file's name as we know it (NULL: not known) */
} game_rules;

#define R(...) { __VA_ARGS__, NULL, NULL, NULL, NULL }
#define RP(...) { __VA_ARGS__, NULL, NULL, NULL }  /* with a prefix */
#define RS(sizes, ...) { __VA_ARGS__, NULL, NULL, sizes, NULL }   /* of these sizes only */
#define RA(as, ...) { __VA_ARGS__, NULL, NULL, NULL, as }   /* installed under this name */
#define RC(...) { __VA_ARGS__, NULL, NULL, NULL, NULL, 1 } /* shared with other games: copied */
/* (Cave Story, GLExcess and Voodoo Lights have no rules: Get the game downloads their data, and nothing
 * else installs it; 0.25.0: a game that can be downloaded needs no Install game files) */
/* a file's SHA-256 as sha256sum prints it, into SUM (80 bytes); 0 when it can't be read */
static int file_sha256(const char *path, char *sum)
{
    /* Pass only a numeric file descriptor to the shell. The filename can contain anything. */
    int fd = open(path, O_RDONLY);
    if (fd < 0)
        return 0;
    char cmd[96];
    snprintf(cmd, sizeof cmd, "sha256sum < /proc/%ld/fd/%d", (long)getpid(), fd);
    FILE *f = popen(cmd, "r");
    int ok = f && fgets(sum, 80, f);
    if (f && pclose(f))
        ok = 0;
    close(fd);
    return ok;
}

/* whether a file is the one with the SHA-256 WANT. The last file's sum is kept while the file stays as it is: the
 * install folder is looked through at every visit of the Games page, and a file of some 30 MB takes the ARM seconds */
static int sha256_is(const char *path, const char *want)
{
    static struct {
        char path[PATHLEN], sum[80];
        struct timespec changed, modified;
        off_t size;
    } last;
    struct stat st;
    if (stat(path, &st))
        return 0;
    if (strcmp(last.path, path) || last.size != st.st_size ||
        last.modified.tv_sec != st.st_mtim.tv_sec || last.modified.tv_nsec != st.st_mtim.tv_nsec ||
        last.changed.tv_sec != st.st_ctim.tv_sec || last.changed.tv_nsec != st.st_ctim.tv_nsec) {
        last.path[0] = 0;
        if (!file_sha256(path, last.sum))
            return 0;
        snprintf(last.path, sizeof last.path, "%s", path);
        last.size = st.st_size, last.modified = st.st_mtim, last.changed = st.st_ctim;
    }
    return !strncmp(last.sum, want, 64);
}

/* Whether an image is of the PSP disc ID ("ULUS-10002"): its volume descriptor (sector 16) names it at 0x373. A .cso
 * holds the sectors deflated, each found by a list of offsets: python3's zlib reads both. */
static int psp_disc(const char *path, const char *id)
{
    /* Pass only a numeric file descriptor to the shell. The filename can contain anything. */
    int fd = open(path, O_RDONLY);
    if (fd < 0)
        return 0;
    char cmd[700], got[16] = "";
    snprintf(cmd, sizeof cmd, "python3 -c 'import struct, zlib\n"
             "f = open(\"/proc/%ld/fd/%d\", \"rb\")\n"
             "h = f.read(24)\n"
             "if h[:4] == b\"CISO\":\n"
             "    size, = struct.unpack(\"<I\", h[16:20])\n"
             "    f.seek(24 + 32768 // size * 4)\n"
             "    a, b = struct.unpack(\"<II\", f.read(8))\n"
             "    f.seek((a & 0x7fffffff) << h[21])\n"
             "    d = f.read(size)\n"
             "    d = d if a >> 31 else zlib.decompressobj(-15).decompress(d)\n"
             "else:\n"
             "    f.seek(32768)\n"
             "    d = f.read(2048)\n"
             "print(d[883:893].decode(\"latin-1\"))' 2> /dev/null", (long)getpid(), fd);
    FILE *f = popen(cmd, "r");
    int ok = f && fgets(got, sizeof got, f) && !strncmp(got, id, strlen(id));
    if (f)
        pclose(f);
    close(fd);
    return ok;
}

/* Whether the disc a .gdi or .cue sheet describes is the Dreamcast disc of that product number and version ("" any;
 * Power Stone 2, USA: "T1211N", "V1.000"): the first bytes of its high-density area's data track (LBA 45000; the
 * .cue's track 3) are the disc's header, IP.BIN, which names the console ("SEGA SEGAKATANA"), the product number at
 * 0x40, spaces after it, and the version at 0x4A. The track's file is looked for beside the sheet, its sectors raw
 * (2352 bytes, the data 16 bytes in) or 2048 */
static int dc_disc(const char *sheet, const char *product, const char *version)
{
    FILE *f = fopen(sheet, "r");
    if (!f)
        return 0;
    char line[700], file[600] = "", cur[600] = "";
    size_t sl = strlen(sheet);
    int ss = 0, track = 0, cue = sl > 4 && !strcasecmp(sheet + sl - 4, ".cue");
    long long off = -1;
    while (off < 0 && fgets(line, sizeof line, f)) {
        char *q = line;
        while (*q == ' ' || *q == '\t')
            q++;
        if (!cue) {
            int n, type, sz;
            unsigned lba;
            if (sscanf(q, "%d %u %d %d", &n, &lba, &type, &sz) != 4 || lba != 45000 || type != 4 ||
                (sz != 2352 && sz != 2048))
                continue;
            for (int k = 0; k < 4; k++) {           /* past the four numbers */
                while (*q == ' ' || *q == '\t')
                    q++;
                while (*q && *q != ' ' && *q != '\t')
                    q++;
            }
            while (*q == ' ' || *q == '\t')
                q++;
            char *e = *q == '"' ? strchr(q + 1, '"') : NULL;
            if (e)
                snprintf(file, sizeof file, "%.*s", (int)(e - q - 1), q + 1);
            else
                sscanf(q, "%599s", file);
            ss = sz, off = 0;
        } else if (!strncasecmp(q, "FILE ", 5)) {
            char *b = strchr(q, '"'), *e = b ? strchr(b + 1, '"') : NULL;
            if (b && e)
                snprintf(cur, sizeof cur, "%.*s", (int)(e - b - 1), b + 1);
            else
                sscanf(q + 5, "%599s", cur);
        } else if (!strncasecmp(q, "TRACK ", 6)) {
            char mode[32] = "";
            if (sscanf(q + 6, "%d %31s", &track, mode) != 2)
                track = 0;
            ss = !strcasecmp(mode, "MODE1/2352") ? 2352 : !strcasecmp(mode, "MODE1/2048") ? 2048 : 0;
        } else if (!strncasecmp(q, "INDEX 01", 8) && track == 3 && ss) {
            int m, sec, fr;
            if (sscanf(q + 8, "%d:%d:%d", &m, &sec, &fr) == 3) {
                snprintf(file, sizeof file, "%s", cur);
                off = ((long long)m * 60 * 75 + sec * 75 + fr) * ss;
            }
        }
    }
    fclose(f);
    if (off < 0 || !file[0] || strchr(file, '/') || strchr(file, '\\'))
        return 0;
    char dir[PATHLEN], path[PATHLEN];
    snprintf(dir, sizeof dir, "%s", sheet);
    char *slash = strrchr(dir, '/');
    if (!slash)
        return 0;
    *slash = 0;
    DIR *d = opendir(dir);
    struct dirent *de;
    path[0] = 0;
    while (d && !path[0] && (de = readdir(d)))
        if (!strcasecmp(de->d_name, file))
            snprintf(path, sizeof path, "%s/%s", dir, de->d_name);
    if (d)
        closedir(d);
    uint8_t ip[0x50];
    FILE *t = path[0] ? fopen(path, "rb") : NULL;
    int ok = t && fseeko(t, off + (ss == 2352 ? 16 : 0), SEEK_SET) == 0 && fread(ip, 1, sizeof ip, t) == sizeof ip;
    if (t)
        fclose(t);
    size_t pl = strlen(product);
    return ok && !memcmp(ip, "SEGA SEGAKATANA", 15) && !memcmp(ip + 0x40, product, pl) && ip[0x40 + pl] == ' ' &&
           !memcmp(ip + 0x4A, version, strlen(version));
}

/* a name of Capcom vs. SNK 2's: a 2 of its own after "SNK" or "CvS" ("Capcom vs. SNK 2 - Millionaire Fighting 2001",
 * not "Capcom vs. SNK 2000") */
static int names_cvs2(const char *name)
{
    const char *q = strcasestr(name, "snk");
    if (!q)
        q = strcasestr(name, "cvs");
    if (!q)
        return 0;
    for (q += 3; *q && !isalnum((unsigned char)*q); q++)
        ;
    return *q == '2' && !isdigit((unsigned char)q[1]);
}

/* the first game's disc of a region by the name dumps have ("Capcom vs. SNK (USA)"; the Japanese one's is "Capcom vs.
 * SNK - Millennium Fight 2000 (Japan)", and "Capcom vs. SNK (Japan)" is taken for it as well) */
static int cvs_named(const char *name)
{
    int snk = !fnmatch("*capcom*snk*", name, FNM_CASEFOLD);
    if (names_cvs2(name) || (!snk && fnmatch("*cvs*", name, FNM_CASEFOLD)))
        return -1;
    if (!fnmatch(snk ? "*capcom*snk*pro*" : "*cvs*pro*", name, FNM_CASEFOLD))
        return CVS_PRO;
    if (!snk)
        return -1;
    return !fnmatch("*snk*usa*", name, FNM_CASEFOLD)      ? CVS_USA
           : !fnmatch("*snk*europe*", name, FNM_CASEFOLD) ? CVS_EUROPE
           : !fnmatch("*snk*millennium*fight*", name, FNM_CASEFOLD) || !fnmatch("*snk*japan*", name, FNM_CASEFOLD)
               ? CVS_JAPAN : -1;
}

/* a sheet by its disc's header, whatever its name; an image that is one file by its name */
int install_cvs_disc(const char *path)
{
    static const char *const PRODUCTS[] = { "T1247M", "T1217M", "T1218N", "T7017D" };       /* CVS_PRO and on */
    const char *name = strrchr(path, '/'), *dot = strrchr(path, '.');
    name = name ? name + 1 : path;
    if (!dot || (strcasecmp(dot, ".gdi") && strcasecmp(dot, ".cue")))
        return cvs_named(name);
    for (int k = CVS_PRO; k <= CVS_EUROPE; k++)
        if (dc_disc(path, PRODUCTS[k], ""))
            return k;
    return -1;
}

int install_disc_own(const char *path)
{
    static const char DISC[] = "/cvspro/disc/";
    const char *name = strrchr(path, '/');
    size_t n = sizeof DISC - 1, l = name ? (size_t)(name + 1 - path) : 0;
    if (l < n || strncasecmp(name + 1 - n, DISC, n))
        return 1;
    const char *dot = strrchr(name, '.');
    int k = install_cvs_disc(path);
    return k == CVS_PRO || (k < 0 && dot && !strcasecmp(dot, ".iso"));
}

#define G(id, rules, gog, sold, folder) { id, rules, (int)(sizeof rules / sizeof rules[0]), sold, folder, gog, NULL }
#define GS(id, rules, setup, sold, folder) { id, rules, (int)(sizeof rules / sizeof rules[0]), sold, folder, 1, setup }
/* the titles' rules (install in ports/NAME/port.toml), with what only they need */
#include "gen/install_rules.inc"
#ifdef PND_OVERLAY
#include "overlay/install_rules.inc"
#endif
static const game_rules GAMES[] = {
#include "gen/install_games.inc"
#ifdef PND_OVERLAY
#include "overlay/install_games.inc"
#endif
};
#define NG ((int)(sizeof GAMES / sizeof GAMES[0]))

/* setup files without a folder that the rules name: one with the folder HOLDS at its top is read as if all of it
 * lay in the folder PLACE (setup-folders in ports/NAME/port.toml) */
static const struct { const char *game, *holds, *place; } SETUP_FOLDERS[] = {
#include "gen/install_setup_folders.inc"
    { NULL, NULL, NULL }
};

static const game_rules *find(const char *id)
{
    for (int i = 0; i < NG; i++)
        if (!strcmp(GAMES[i].game, id))
            return &GAMES[i];
    return NULL;
}

int install_known(const char *id) { return find(id) != NULL; }

int install_addons(const char *id)
{
    const game_rules *g = find(id);
    for (int i = 0; g && i < g->n; i++)
        if (!g->r[i].need && g->r[i].dest && !strcmp(g->r[i].dest, "addons"))
            return 1;
    return 0;
}

/* the ways to get a game's files into the install folder (two ways, GOG's setup file first):
 * where it is sold, then the ways, numbered */
const char *install_sold(const char *id)
{
    const game_rules *g = find(id);
    return g ? g->sold : "";
}

int install_ways(const char *id, char *w1, size_t n1, char *w2, size_t n2)
{
    const game_rules *g = find(id);
    if (!g)
        return 0;
    char *w[2] = { w1, w2 };
    size_t n[2] = { n1, n2 };
    int k = 0;
    if (g->gog < 0) {                   /* no PC game: a ROM set, a disc (gibletto's ports) */
        snprintf(w[k], n[k], "Copy %s into the install folder or to the top of a USB drive.", g->folder);
        return 1;
    }
    if (g->gog == 1 && g->setup)
        snprintf(w[k], n[k], "GOG setup file: put %s (a newer version's number may differ) into the install folder "
                 "or at the top of a USB drive, as is. Pinedra Collection unpacks it right on the MiSTer.", g->setup), k++;
    else if (g->gog == 1)
        snprintf(w[k], n[k], "GOG setup file: put setup_....exe (plus its .bin parts, if any) into the install "
                 "folder or at the top of a USB drive, as is. Pinedra Collection unpacks it right on the MiSTer."), k++;
    if (g->gog == 3) {                  /* itch.io alone has it */
        snprintf(w[k], n[k], "From itch.io, unpacked on a PC: copy %s into the install folder or to the top of a USB drive.",
                 g->folder);
        return k + 1;
    }
    snprintf(w[k], n[k], "From an install on a PC (%s): copy %s into the install folder or to the top of a USB drive.",
             g->gog ? "GOG or Steam" : "Steam", g->folder);
    return k + 1;
}

/* ---- the install folder's files ------------------------------------------------------------ */

static char tools[PATHLEN] = ".";
void install_tools(const char *dir) { snprintf(tools, sizeof tools, "%s", dir); }

const char *install_cacert(void)
{
    static const char *const pem[] = { "/media/fat/Scripts/.config/downloader/cacert.pem", "/media/fat/pinedra/cacert.pem" };
    for (int i = 0; i < 2; i++)
        if (access(pem[i], R_OK) == 0)
            return pem[i];
    return NULL;
}

typedef struct {
    char *path;             /* a real file, or "<setup file>.contents/<path inside>" */
    long long size;
    int inst;               /* the setup file (setups[]), -1 a real file */
    const char *inner;      /* the path inside the setup file */
    size_t top;             /* the length of its install folder's path (the card's, or a USB drive's) */
    size_t dl;              /* the length of its folder's path; its name follows the slash there */
    int rerelease;          /* in_rerelease(path) */
} found;
static found *fl;
static int nfl, capfl;

/* Where game files are looked for: the card's install folder (ROOT/install), and the USB drives (0.57.0), at
 * their top: files that lie there, and folders there with what is below them (usb_collect). A USB drive's files are
 * only read: they are copied, and a setup file there is unpacked on the card and stays. MiSTer mounts one drive at
 * two places (usb0 and usb2, say), so a drive is told by its top folder's device and inode */
#define USB_DRIVES 8
static const char *usb_base = "/media/usb";     /* (the host tests set another) */
static struct { char path[256]; dev_t dev; ino_t ino; } usb[USB_DRIVES];
static int nusb;

static void usb_find(const char *root)
{
    struct stat st, card;
    char p[PATHLEN + 4];
    snprintf(p, sizeof p, "%s/..", root);
    int have = stat(p, &card) == 0;     /* (a MiSTer that has its card's files on a USB drive) */
    nusb = 0;
    for (int i = 0; i < USB_DRIVES; i++) {
        if (snprintf(usb[nusb].path, sizeof usb[0].path, "%s%d", usb_base, i) >= (int)sizeof usb[0].path ||
            stat(usb[nusb].path, &st) || !S_ISDIR(st.st_mode))
            continue;
        int seen = have && st.st_dev == card.st_dev && st.st_ino == card.st_ino;
        for (int k = 0; k < nusb; k++)
            seen |= usb[k].dev == st.st_dev && usb[k].ino == st.st_ino;
        if (!seen)
            usb[nusb].dev = st.st_dev, usb[nusb++].ino = st.st_ino;
    }
}

/* whether PATH lies on a USB drive: by the path alone, as the install's thread asks too, beside
 * a scan that may be looking for the drives anew */
int install_on_usb(const char *path)
{
    size_t n = strlen(usb_base);
    return !strncmp(path, usb_base, n) && path[n] >= '0' && path[n] < '0' + USB_DRIVES &&
           path[n + 1] == '/';
}

static size_t cur_top;              /* the install folder that is being read (found.top) */

/* What the last reading saw that tells of a change (install_changed): every folder with its time, which a file put
 * into it or taken out of it moves, and each file written shortly before, which may still be growing. [0] the
 * card's install folder, [1] the USB drives' */
#define SAW_RECENT 600          /* seconds */
static struct saw { char *path; struct timespec m; long long size; int dir; } *saw[2];
static int nsaw[2], capsaw[2];
static time_t saw_at;

static void saw_reset(int l)
{
    while (nsaw[l])
        free(saw[l][--nsaw[l]].path);
}

static void saw_add(int l, const char *path, const struct stat *st)
{
    int dir = S_ISDIR(st->st_mode);
    if (!dir && st->st_mtime < time(NULL) - SAW_RECENT)
        return;
    if (nsaw[l] == capsaw[l])
        saw[l] = realloc(saw[l], (size_t)(capsaw[l] = capsaw[l] ? capsaw[l] * 2 : 64) * sizeof *saw[l]);
    saw[l][nsaw[l]++] = (struct saw){ strdup(path), st->st_mtim, dir ? 0 : (long long)st->st_size, dir };
}

/* below a folder "rerelease": the data of Quake's 2021 edition, which lies beside the original's
 * in a Steam or GOG installation under the same folder names (rerelease/id1 beside id1) */
static int in_rerelease(const char *path)
{
    return strcasestr(path, "/rerelease/") != NULL;
}

static void push(const char *path, long long size, int inst, const char *inner)
{
    if (nfl == capfl) {
        capfl = capfl ? capfl * 2 : 256;
        fl = realloc(fl, (size_t)capfl * sizeof *fl);
    }
    fl[nfl].path = strdup(path);
    fl[nfl].size = size;
    fl[nfl].inst = inst;
    fl[nfl].top = cur_top;
    fl[nfl].dl = (size_t)(strrchr(path, '/') - path);
    fl[nfl].rerelease = in_rerelease(path);
    fl[nfl].inner = inner ? fl[nfl].path + strlen(path) - strlen(inner) : NULL;
    nfl++;
}

/* the setup files seen in this scan, and their listings (kept while the file does not change) */
#define MAXSETUP 16
static struct {
    char path[1024];
    time_t mtime;
    long long size;
    int kind;               /* PAK_Q1: holds id1/pak0.pak, PAK_Q2: baseq2/pak0.pak */
    int ok;                 /* innoextract (7zr) read it */
    int arch;               /* 0 a GOG setup file (innoextract), 1 a 7-Zip archive (7zr) */
    size_t top;             /* its install folder's path (found.top) */
    char lang[12];          /* the language its listing was made for */
    char *list;             /* "size path" lines */
} setups[MAXSETUP];
static int nsetups;

/* whether the setup file PATH is a 7-Zip archive (its listing's, else by its name) */
static int setups_arch(const char *path)
{
    for (int k = 0; k < nsetups; k++)
        if (!strcmp(setups[k].path, path))
            return setups[k].arch;
    return !fnmatch("*.7z", path, FNM_CASEFOLD);
}

static void list_setup(const char *path, const struct stat *st, int arch)
{
    int k;
    for (k = 0; k < nsetups; k++)
        if (!strcmp(setups[k].path, path))
            break;
    if (k == nsetups) {
        if (nsetups == MAXSETUP)
            return;
        nsetups++;
        memset(&setups[k], 0, sizeof setups[k]);
        snprintf(setups[k].path, sizeof setups[k].path, "%s", path);
    }
    setups[k].top = cur_top;
    if (setups[k].list && setups[k].mtime == st->st_mtime && setups[k].size == st->st_size
        && (arch || !strcmp(setups[k].lang, gog_lang)))
        return;
    free(setups[k].list);
    setups[k].list = NULL;
    setups[k].mtime = st->st_mtime, setups[k].size = st->st_size;
    setups[k].ok = 0, setups[k].kind = PAK_ANY, setups[k].arch = arch;
    snprintf(setups[k].lang, sizeof setups[k].lang, "%s", gog_lang);
    if (strchr(path, '\''))             /* (it would end the quotes of the command below) */
        return;
    char cmd[2300];
    if (arch)                           /* 7zr's technical list: "Path = ", "Size = ", "Folder = +" a file each */
        snprintf(cmd, sizeof cmd, "'%s/7zr' l -slt -ba '%s' 2>/dev/null", tools, path);
    else
        snprintf(cmd, sizeof cmd, "'%s/innoextract' -l -s --list-sizes --collisions=rename --default-language %s"
                 " '%s' 2>/dev/null", tools, gog_lang, path);
    FILE *p = popen(cmd, "r");
    if (!p)
        return;
    size_t cap = 1 << 16, len = 0;
    char *buf = malloc(cap), line[2048], name[2048] = "";
    long long sz = -1;
    int folder = 0;
    while (fgets(line, sizeof line, p)) {
        if (arch) {
            /* into innoextract's "size path" lines: a file's when its block ends (an empty line) */
            line[strcspn(line, "\r\n")] = 0;
            if (!strncmp(line, "Path = ", 7))
                snprintf(name, sizeof name, "%s", line + 7);
            else if (!strncmp(line, "Size = ", 7))
                sz = atoll(line + 7);
            else if (!strncmp(line, "Folder = +", 10) || (!strncmp(line, "Attributes = ", 13) && line[13] == 'D'))
                folder = 1;
            if (line[0])
                continue;
            if (name[0] && sz >= 0 && !folder)
                snprintf(line, sizeof line, "%lld %.2000s\n", sz, name);
            else
                line[0] = 0;
            name[0] = 0, sz = -1, folder = 0;
        }
        size_t n = strlen(line);
        if (len + n + 1 > cap)
            buf = realloc(buf, cap *= 2);
        memcpy(buf + len, line, n);
        len += n;
    }
    if (arch && name[0] && sz >= 0 && !folder) {        /* the last block, without an empty line after it */
        char l2[2100];
        int n = snprintf(l2, sizeof l2, "%lld %.2000s\n", sz, name);
        if (len + (size_t)n + 1 > cap)
            buf = realloc(buf, cap += (size_t)n + 1);
        memcpy(buf + len, l2, (size_t)n);
        len += (size_t)n;
    }
    buf[len] = 0;
    setups[k].ok = pclose(p) == 0 && len > 0;
    setups[k].list = buf;
    setups[k].kind = strcasestr(buf, "id1/pak0.pak") ? PAK_Q1 : strcasestr(buf, "baseq2/pak0.pak") ? PAK_Q2 : PAK_ANY;
}

/* The files a setup file holds once more: for another language than the one asked for. innoextract
 * (--collisions=rename) lists such a file as PATH@LANGUAGE, and one that shares its path for another
 * reason as PATH$N. Neither goes into the found files: the plain PATH is the one that is unpacked. */
typedef struct {
    int inst;               /* its setup file (setups[]) */
    char *path;             /* the path inside, without the language */
    char lang[12];
} variant;
static variant *vl;
static int nvl, capvl;

/* 1: INNER is a language's own file (the language into LANG, the path cut before the @); 2: renamed
 * for another reason; 0: a plain path */
static int renamed(char *inner, char *lang, size_t n)
{
    char *base = strrchr(inner, '/');
    base = base ? base + 1 : inner;
    char *at = strrchr(base, '@'), *d = strrchr(base, '$');
    if (at && at != base && isalpha((unsigned char)at[1]) && isalpha((unsigned char)at[2]) && strlen(at + 1) < n) {
        const char *c = at + 1;
        while (isalnum((unsigned char)*c) || *c == '-')
            c++;
        if (!*c) {
            snprintf(lang, n, "%s", at + 1);
            *at = 0;
            return 1;
        }
    }
    if (d && d != base && d[1] && strspn(d + 1, "0123456789") == strlen(d + 1))
        return 2;
    return 0;
}

static int cur_saw;             /* the card's install folder is being read: saw_add takes it */

static int collect(const char *p, const struct stat *st, int flag, struct FTW *f)
{
    (void)f;
    if (cur_saw && (flag == FTW_D || flag == FTW_F))
        saw_add(0, p, st);
    if (flag != FTW_F || strstr(p, "/.unpack/"))
        return 0;
    const char *name = strrchr(p, '/') + 1;
    if (!strncmp(name, "._", 2))        /* what macOS writes beside a file on a USB stick */
        return 0;
    if (!fnmatch("setup_*.exe", name, FNM_CASEFOLD))
        list_setup(p, st, 0);
    else if (!fnmatch("*.7z", name, FNM_CASEFOLD))
        list_setup(p, st, 1);
    push(p, st->st_size, -1, NULL);
    return 0;
}

static void collect_setups(void)
{
    for (int k = 0; k < nsetups; k++) {
        if (!setups[k].ok || access(setups[k].path, F_OK))
            continue;
        for (char *l = setups[k].list; *l;) {
            char *e = strchr(l, '\n');
            if (e)
                *e = 0;
            char *sp = strchr(l, ' ');
            char lang[12];
            int ren = sp && sp[1] && !setups[k].arch ? renamed(sp + 1, lang, sizeof lang) : 0;
            if (ren == 1) {
                if (nvl == capvl) {
                    capvl = capvl ? capvl * 2 : 32;
                    vl = realloc(vl, (size_t)capvl * sizeof *vl);
                }
                vl[nvl].inst = k;
                vl[nvl].path = strdup(sp + 1);
                snprintf(vl[nvl].lang, sizeof vl[nvl].lang, "%s", lang);
                nvl++;
                sp[1 + strlen(sp + 1)] = '@';       /* the listing as it was: it is kept */
            } else if (!ren && sp && sp[1] && sp[strlen(sp) - 1] != '/' && strlen(setups[k].path) + strlen(sp) + 11 < 2200) {
                char path[2200];
                snprintf(path, sizeof path, "%s.contents/%s", setups[k].path, sp + 1);
                cur_top = setups[k].top;
                push(path, atoll(l), k, sp + 1);
            }
            if (!e)
                break;
            *e = '\n';
            l = e + 1;
        }
    }
}

/* What was collected, kept between install_hold and install_release: the page asks for every game in a row, and
 * the install folder is read once for all of them */
static int held, held_have;

static void collect_drop(void)
{
    held_have = 0;
    for (int i = 0; i < nfl; i++)
        free(fl[i].path);
    free(fl);
    fl = NULL;
    nfl = capfl = 0;
    for (int i = 0; i < nvl; i++)
        free(vl[i].path);
    free(vl);
    vl = NULL;
    nvl = capvl = 0;
}

static void collect_free(void)
{
    if (!held)
        collect_drop();
}

/* a file of that name (any case) in that directory of the found files */
/* a name, or a pattern (fnmatch, any case: gibletto's ports' disc images, 0.21.0) */
static int name_is(const char *pat, const char *name)
{
    return strpbrk(pat, "*?[") ? !fnmatch(pat, name, FNM_CASEFOLD | FNM_PATHNAME) : !strcasecmp(name, pat);
}

static int src_has(const char *dir, const char *name)
{
    size_t n = strlen(dir);
    for (int i = 0; i < nfl; i++)
        if (!strncasecmp(fl[i].path, dir, n) && fl[i].path[n] == '/' && name_is(name, fl[i].path + n + 1))
            return 1;
    return 0;
}

/* the found files' directories that hold a file of that name (any case): a tree rule's bases,
 * looked up once per rule (searching every file at each level above every file took seconds on
 * the MiSTer with a setup file's 1590 files) */
static int marker_dirs(const rule *r, const char *const *place, char ***out)
{
    const char *name = r->beside;
    int n = 0;
    *out = NULL;
    /* "FOLDER/FILE": a file matching FILE in a folder whose name matches FOLDER (a disc's .gdi named
     * disc.gdi, the game's name on its folder: 0.21.0) */
    char dpat[256] = "";
    const char *fpat = name, *sl = strrchr(name, '/');
    if (sl && sl - name < (int)sizeof dpat)
        snprintf(dpat, sizeof dpat, "%.*s", (int)(sl - name), name), fpat = sl + 1;
    for (int i = 0; i < nfl; i++) {
        const char *b = strrchr(fl[i].path, '/');
        if (b && b > fl[i].path && name_is(fpat, b + 1) && dpat[0]) {
            const char *db = b;
            while (db > fl[i].path && db[-1] != '/')
                db--;
            char dn[256];
            snprintf(dn, sizeof dn, "%.*s", (int)(b - db), db);
            if (fl[i].inst >= 0 && place[fl[i].inst] && !strchr(fl[i].inner, '/'))
                snprintf(dn, sizeof dn, "%s", place[fl[i].inst]);
            if (!name_is(dpat, dn))
                continue;
        }
        if (b && b > fl[i].path && name_is(fpat, b + 1)) {
            /* a title's own look at the marker (check) */
#include "gen/install_folder_checks.inc"
            *out = realloc(*out, (size_t)(n + 1) * sizeof **out);
            (*out)[n++] = strndup(fl[i].path, (size_t)(b - fl[i].path));
        }
    }
    return n;
}

/* the rule's file beside the found one: in its directory, or with "../" in that one's parent */
static int beside_ok(const char *parent, const char *beside)
{
    if (strncmp(beside, "../", 3))
        return src_has(parent, beside);
    char up[PATHLEN];
    snprintf(up, sizeof up, "%s", parent);
    char *s = strrchr(up, '/');
    if (!s)
        return 0;
    *s = 0;
    return src_has(up, beside + 3);
}

/* a file of that name (any case) in a directory on the card */
static int dst_has(const char *dir, const char *name)
{
    DIR *d = opendir(dir);
    if (!d)
        return 0;
    struct dirent *e;
    int r = 0;
    while (!r && (e = readdir(d)))
        r = !fnmatch(name, e->d_name, FNM_CASEFOLD);
    closedir(d);
    return r;
}

/* the name a rule's file is installed under */
static void installed_name(const rule *r, const char *name, char *nm, size_t n)
{
    snprintf(nm, n, "%s", r->as ? r->as : name);
    if (!r->as && r->lower)
        for (char *c = nm; *c; c++)
            *c = (char)(r->lower == 2 ? toupper((unsigned char)*c) : tolower((unsigned char)*c));
}

/* whether a file of the rule's is in its place: a regular file, of a size the rule takes */
static int in_place(const char *gdir, const rule *r)
{
    char dir[PATHLEN], p[PATHLEN + 300], nm[256];
    struct stat st;
    snprintf(dir, sizeof dir, "%s%s%s", gdir, *r->dest ? "/" : "", r->dest);
    int some = !r->as && strpbrk(r->pattern, "*?[") != NULL, found = 0;
    DIR *d = some ? opendir(dir) : NULL;
    installed_name(r, r->pattern, nm, sizeof nm);
    while (!found && (!some || d)) {
        struct dirent *e = some ? readdir(d) : NULL;
        if (some && !e)
            break;
        if (some && fnmatch(r->pattern, e->d_name, FNM_CASEFOLD | FNM_PERIOD))
            continue;
        snprintf(p, sizeof p, "%s/%s", dir, some ? e->d_name : nm);
        found = !stat(p, &st) && S_ISREG(st.st_mode);
        const long long *z = r->sizes;
        while (found && z && *z && *z != st.st_size)
            z++;
        found = found && (!z || *z);
        if (!some)
            break;
    }
    if (d)
        closedir(d);
    return found;
}

int install_editions(const char *game_id, const char *gdir, unsigned *there)
{
    const game_rules *g = find(game_id);
    int n = 0;
    unsigned alone = 0, lacks = 0;
    for (int k = 0; g && k < g->n; k++) {
        const rule *r = &g->r[k];
        if (!r->edition)
            return 0;
        unsigned bit = 1u << (r->edition - 1);
        if (r->edition > n)
            n = r->edition;
        if (r->alone)
            alone |= in_place(gdir, r) ? bit : 0;
        else if (r->need && !((alone | lacks) & bit) && !in_place(gdir, r))
            lacks |= bit;
    }
    *there = ((1u << n) - 1) & (alone | ~lacks);
    return n;
}

/* whether the directory path ends in the anchor's components (any case) */
static int ends_with_ci(const char *dir, const char *anchor)
{
    if (!*anchor)
        return 1;
    size_t n = strlen(dir), m = strlen(anchor);
    return n >= m && !strcasecmp(dir + n - m, anchor) && (n == m || dir[n - m - 1] == '/');
}

/* what a pak holds: progs.dat (Quake), pics/ or .wal textures (Quake II) */
static int pak_kind(const char *path)
{
    FILE *f = fopen(path, "rb");
    if (!f)
        return PAK_ANY;
    unsigned char h[12];
    int kind = PAK_ANY;
    if (fread(h, 1, 12, f) == 12 && !memcmp(h, "PACK", 4)) {
        uint32_t ofs = h[4] | h[5] << 8 | h[6] << 16 | (uint32_t)h[7] << 24;
        uint32_t len = h[8] | h[9] << 8 | h[10] << 16 | (uint32_t)h[11] << 24;
        if (len > (8u << 20))
            len = 8u << 20;
        unsigned char *d = malloc(len);
        if (d && fseek(f, (long)ofs, SEEK_SET) == 0 && fread(d, 1, len, f) == len)
            for (uint32_t i = 0; i + 64 <= len && kind == PAK_ANY; i += 64) {
                char name[57];
                memcpy(name, d + i, 56);
                name[56] = 0;
                size_t n = strlen(name);
                if (!strcmp(name, "progs.dat"))
                    kind = PAK_Q1;
                else if (!strncmp(name, "pics/", 5) || (n > 4 && !strcmp(name + n - 4, ".wal")))
                    kind = PAK_Q2;
            }
        free(d);
    }
    fclose(f);
    return kind;
}

/* whether a pak's directory has a file of this name (any case) */
static int pak_holds(const char *path, const char *entry)
{
    FILE *f = fopen(path, "rb");
    if (!f)
        return 0;
    unsigned char h[12];
    int has = 0;
    if (fread(h, 1, 12, f) == 12 && !memcmp(h, "PACK", 4)) {
        uint32_t ofs = h[4] | h[5] << 8 | h[6] << 16 | (uint32_t)h[7] << 24;
        uint32_t len = h[8] | h[9] << 8 | h[10] << 16 | (uint32_t)h[11] << 24;
        if (len > (8u << 20))
            len = 8u << 20;
        unsigned char *d = malloc(len);
        if (d && fseek(f, (long)ofs, SEEK_SET) == 0 && fread(d, 1, len, f) == len)
            for (uint32_t i = 0; i + 64 <= len && !has; i += 64) {
                char name[57];
                memcpy(name, d + i, 56);
                name[56] = 0;
                has = !strcasecmp(name, entry);
            }
        free(d);
    }
    fclose(f);
    return has;
}

/* The files a disc image's sheet names: a .gdi's tracks (a line "N LBA TYPE SECTORSIZE NAME OFFSET", the name
 * in quotes where it has spaces) and a .cue's (FILE "NAME" BINARY). Up to MAX names into NAMES; 0 for a file
 * that is neither, or that cannot be read */
#define SHEET_MAX 100
static int sheet_names(const char *path, char names[][256], int max)
{
    const char *dot = strrchr(path, '.');
    int gdi = dot && !strcasecmp(dot, ".gdi"), cue = dot && !strcasecmp(dot, ".cue"), n = 0;
    FILE *f = gdi || cue ? fopen(path, "r") : NULL;
    if (!f)
        return 0;
    char line[1024];
    while (n < max && fgets(line, sizeof line, f)) {
        char *q = line + strspn(line, " \t\xef\xbb\xbf");     /* (a sheet saved with a byte order mark) */
        if (cue) {
            if (strncasecmp(q, "FILE", 4) || !strchr(" \t", q[4]))
                continue;
            q += 4;
        } else {
            int skipped = 0;                /* four numbers, then the name; the first line has one alone */
            for (; skipped < 4; skipped++) {
                q += strspn(q, " \t");
                size_t d = strspn(q, "0123456789");
                if (!d)
                    break;
                q += d;
            }
            if (skipped < 4)
                continue;
        }
        q += strspn(q, " \t");
        size_t len;
        if (*q == '"') {
            q++;
            len = strcspn(q, "\"\r\n");
        } else
            len = strcspn(q, " \t\r\n");
        /* a name alone: a sheet that names a path is not followed out of its folder */
        if (!len || len >= sizeof names[0] || memchr(q, '/', len) || memchr(q, '\\', len))
            continue;
        snprintf(names[n], sizeof names[0], "%.*s", (int)len, q);
        int seen = 0;
        for (int i = 0; i < n; i++)
            seen |= !strcasecmp(names[i], names[n]);
        n += !seen;
    }
    fclose(f);
    return n;
}
static int is_sheet(const char *name)
{
    const char *dot = name ? strrchr(name, '.') : NULL;
    return dot && (!strcasecmp(dot, ".gdi") || !strcasecmp(dot, ".cue"));
}

static void add(inst_plan *p, const found *f, const char *dst)
{
    const char *src = f->inst >= 0 ? f->inner : f->path;
    for (int i = 0; i < p->nfiles; i++)
        if (!strcmp(p->files[i].dst, dst))
            return;
    int ii = -1;
    if (f->inst >= 0) {
        for (ii = 0; ii < p->ninst && strcmp(p->inst[ii], setups[f->inst].path); ii++)
            ;
        if (ii == p->ninst) {
            if (p->ninst == INST_MAX)
                return;
            snprintf(p->inst[p->ninst++], sizeof p->inst[0], "%s", setups[f->inst].path);
        }
        p->unpack += f->size;
    }
    p->files = realloc(p->files, (size_t)(p->nfiles + 1) * sizeof *p->files);
    inst_file *o = &p->files[p->nfiles++];
    snprintf(o->src, sizeof o->src, "%s", src);
    snprintf(o->dst, sizeof o->dst, "%s", dst);
    o->repair = 0;
    o->size = f->size;
    o->inst = ii;
    o->keep = f->inst < 0 && install_on_usb(f->path);           /* a USB drive's file is copied */
    p->usb += install_on_usb(f->path);
    p->total += f->size;
}

/* the game's files among the found ones (only = a setup file's: from it alone) into the plan; keep:
 * the plan's completeness (another game's) left as it is */
/* where a game's files go (install_dest): its data folder; without a function root/DIR */
static const char *(*dest_fn)(const char *dir);
void install_dest(const char *(*fn)(const char *dir)) { dest_fn = fn; }
static void game_path(char *out, size_t n, const char *root, const char *dir)
{
    if (dest_fn)
        snprintf(out, n, "%s", dest_fn(dir));
    else
        snprintf(out, n, "%s/%s", root, dir);
}

/* a file of exactly that name (any case) in a directory on the card: a name is no pattern here (a dump's name
 * may hold "[!]") */
static int dir_has_ci(const char *dir, const char *name)
{
    DIR *d = opendir(dir);
    if (!d)
        return 0;
    struct dirent *e;
    int r = 0;
    while (!r && (e = readdir(d)))
        r = !strcasecmp(name, e->d_name);
    closedir(d);
    return r;
}

/* A disc image's sheet brings the files it names (0.46.3). A rule takes a file by its name, and a sheet's
 * tracks are often named track01.bin, track02.raw, track03.bin: with the image's files put straight into the
 * install folder, the .gdi was taken by its name and its tracks were left behind, and the game then missed
 * track03.bin (a player's Crazy Taxi). A folder of the image's own was taken whole all along.
 * sheet: the sheet's file; from: the directory its tracks are looked for in, NULL for anywhere in the install
 * folder (a sheet that is in place already without them: the top of the install folder first, else a file that
 * is the only one of its name); ddir: where they go. Loose files alone. */
static void sheet_tracks(inst_plan *p, const char *sheet, const char *from, const char *ddir)
{
    static char names[SHEET_MAX][256];
    int n = sheet_names(sheet, names, SHEET_MAX);
    for (int t = 0; t < n; t++) {
        if (dir_has_ci(ddir, names[t]))
            continue;
        int take = -1, count = 0;
        for (int i = 0; i < nfl; i++) {
            const char *slash = strrchr(fl[i].path, '/');
            if (fl[i].inst >= 0 || !slash || strcasecmp(slash + 1, names[t]))
                continue;
            size_t dl = (size_t)(slash - fl[i].path);
            if (from) {
                if (strlen(from) == dl && !strncasecmp(fl[i].path, from, dl))
                    take = i, count = 1;
            } else if (fl[i].top == dl) {
                take = i, count = 1;
                break;
            } else {
                if (!count)
                    take = i;
                count++;
            }
        }
        if (take < 0 || count != 1)
            continue;
        char dst[2300];
        snprintf(dst, sizeof dst, "%s/%s", ddir, strrchr(fl[take].path, '/') + 1);
        add(p, &fl[take], dst);
    }
}

/* two files that begin alike, of one size (a disc's track 3 begins with its header) */
static int same_start(const char *a, const char *b)
{
    char x[4096], y[4096];
    struct stat sa, sb;
    FILE *f = fopen(a, "rb"), *h = fopen(b, "rb");
    int r = f && h && fstat(fileno(f), &sa) == 0 && fstat(fileno(h), &sb) == 0 && sa.st_size == sb.st_size;
    if (r) {
        size_t n = fread(x, 1, sizeof x, f);
        r = n == fread(y, 1, sizeof y, h) && !memcmp(x, y, n);
    }
    if (f)
        fclose(f);
    if (h)
        fclose(h);
    return r;
}

/* Several discs into one folder (Capcom vs. SNK Pro's port's): a file of the sheet's (itself, or a track beside it in
 * FROM) would go where another disc's lies or is about to go, as every .gdi may call its tracks track01.bin and so on.
 * Such a disc stays in the install folder whole: the sheet alone would name the other disc's tracks */
static int tracks_taken(const inst_plan *p, const char *sheet, const char *from, const char *ddir)
{
    static char names[SHEET_MAX + 1][256];
    int n = sheet_names(sheet, names, SHEET_MAX);
    snprintf(names[n++], sizeof names[0], "%s", strrchr(sheet, '/') + 1);
    for (int t = 0; t < n; t++) {
        const char *src = NULL;
        size_t dl = strlen(from);
        for (int i = 0; i < nfl && !src; i++)
            if (fl[i].inst < 0 && !strncasecmp(fl[i].path, from, dl) && fl[i].path[dl] == '/' &&
                !strcasecmp(fl[i].path + dl + 1, names[t]))
                src = fl[i].path;
        if (!src)
            continue;                   /* (moved already, by an install that was stopped) */
        char dst[2300];
        for (int i = 0; i < p->nfiles; i++) {
            snprintf(dst, sizeof dst, "%s/%s", ddir, names[t]);
            if (!strcasecmp(p->files[i].dst, dst) && !same_start(p->files[i].src, src))
                return 1;
        }
        DIR *d = opendir(ddir);
        struct dirent *e;
        int other = 0;
        while (d && !other && (e = readdir(d)))
            if (!strcasecmp(e->d_name, names[t])) {
                snprintf(dst, sizeof dst, "%s/%s", ddir, e->d_name);
                other = !same_start(dst, src);
            }
        if (d)
            closedir(d);
        if (other)
            return 1;
    }
    return 0;
}

/* whether the first part of the path REL has that name (any case) */
static int top_is(const char *rel, const char *name)
{
    size_t n = strcspn(rel, "/");
    return strlen(name) == n && !strncasecmp(rel, name, n);
}

/* a tree's file whose marker lies in the install folder itself (or at a USB drive's top): whether the rule names it */
static int loose_ok(const rule *r, const found *f, char *const *bases, int nb)
{
    int here = 0;
    for (int j = 0; j < nb && !here; j++)
        here = strlen(bases[j]) == f->top && !strncasecmp(bases[j], f->path, f->top);
    for (const char *const *l = r->loose; here && *l; l++)
        if (top_is(f->path + f->top + 1, *l))
            return 1;
    return 0;
}

static void scan_game(const char *root, const game_rules *g, const char *dir, inst_plan *p, const char *only,
                      int keep)
{
    char gdir[PATHLEN];
    game_path(gdir, sizeof gdir, root, dir);
    int satisfied[g->n + 1];
    memset(satisfied, 0, sizeof satisfied);
    int several = g->n && g->r[0].edition;      /* editions side by side */
    unsigned brought = 0, alone = 0;            /* those the plan has files of, those one file is enough for */
    const char *place[MAXSETUP] = { NULL };     /* the folder a setup file is read as (SETUP_FOLDERS) */
    for (int s = 0; SETUP_FOLDERS[s].game; s++)
        for (int i = 0; i < nfl && !strcmp(SETUP_FOLDERS[s].game, g->game); i++) {
            size_t n = strlen(SETUP_FOLDERS[s].holds);
            if (fl[i].inst >= 0 && !strncasecmp(fl[i].inner, SETUP_FOLDERS[s].holds, n) && fl[i].inner[n] == '/')
                place[fl[i].inst] = SETUP_FOLDERS[s].place;
        }
    for (int k = 0; k < g->n; k++) {
        const rule *r = &g->r[k];
        char ddir[PATHLEN];
        snprintf(ddir, sizeof ddir, "%s%s%s", gdir, *r->dest ? "/" : "", r->dest);
        if (several ? (r->need || r->alone) && in_place(gdir, r) : r->pattern && r->need && dst_has(ddir, r->pattern))
            satisfied[k] = 1;
        char **bases = NULL;
        int nb = 0;
        if (r->sub && !(nb = marker_dirs(r, place, &bases)))
            continue;
        /* twice through the files: what lies below a folder "rerelease" last, so that of two
         * files for one place the original's is taken (add() keeps the first) */
        int plain = r->pattern && !strpbrk(r->pattern, "*?[\\"), there = access(ddir, F_OK) == 0;
        for (int pass = 0; pass < 2; pass++)
        for (int i = 0; i < nfl; i++) {
            /* the name first: thousands of files, and few are the rule's */
            const char *name = fl[i].path + fl[i].dl + 1;
            if (fl[i].rerelease != pass)
                continue;
            if (!r->sub && (plain ? strcasecmp(r->pattern, name) : fnmatch(r->pattern, name, FNM_CASEFOLD)))
                continue;
            if (only && (fl[i].inst < 0 || strcmp(setups[fl[i].inst].path, only)))
                continue;
            char parent[PATHLEN], dst[2300];
            int shows = 1;              /* the file shows that the rule has what it needs */
            snprintf(parent, sizeof parent, "%.*s", (int)fl[i].dl, fl[i].path);
            if (r->sub) {
                /* a tree: the nearest directory above holding the marker is the base */
                char base[PATHLEN];
                snprintf(base, sizeof base, "%s", parent);
                int ok = 0;
                while (!ok && strlen(base) > fl[i].top) {
                    for (int j = 0; j < nb && !ok; j++)
                        ok = !strcasecmp(base, bases[j]);
                    if (!ok)
                        *strrchr(base, '/') = 0;
                }
                if (!ok && r->loose)
                    ok = loose_ok(r, &fl[i], bases, nb);
                if (!ok)
                    continue;
                const char *rel = fl[i].path + strlen(base) + 1;
                size_t sl = strlen(r->sub);
                if (sl) {
                    if (strncasecmp(rel, r->sub, sl) || rel[sl] != '/')
                        continue;
                    rel += sl + 1;
                }
                snprintf(dst, sizeof dst, "%s/%s", ddir, rel);
                shows = !r->need || top_is(rel, r->pattern);
            } else {
                char as_in[2 * PATHLEN];        /* its folder as the rules see it */
                const char *folder = parent;
                if (fl[i].inst >= 0 && place[fl[i].inst]) {
                    const char *e = strrchr(fl[i].inner, '/');
                    snprintf(as_in, sizeof as_in, "/%s%s%.*s", place[fl[i].inst], e ? "/" : "",
                             e ? (int)(e - fl[i].inner) : 0, fl[i].inner);
                    folder = as_in;
                }
                int placed = ends_with_ci(folder, r->anchor) && (!r->beside || beside_ok(parent, r->beside)) &&
                             (r->pak == PAK_ANY ||
                              (fl[i].inst >= 0 ? setups[fl[i].inst].kind : pak_kind(fl[i].path)) == r->pak);
                if (r->sizes) {         /* a file of the name and another size is not the rule's at all */
                    const long long *z = r->sizes;
                    while (*z && *z != fl[i].size)
                        z++;
                    if (!*z)
                        continue;
                }
                /* a title's own look at the file (releases, psp-disc, dreamcast-disc, check) */
#include "gen/install_checks.inc"
                /* or by what it holds, wherever it lies */
                if (!placed && !(r->holds && fl[i].inst < 0 && pak_holds(fl[i].path, r->holds)))
                    continue;
                char nm[256];
                installed_name(r, name, nm, sizeof nm);
                snprintf(dst, sizeof dst, "%s/%s%s", ddir, r->prefix ? r->prefix : "", nm);
            }
            satisfied[k] |= shows;
            if (!r->sub && fl[i].inst < 0 && is_sheet(name))
                sheet_tracks(p, fl[i].path, parent, ddir);    /* the files it names, from beside it */
            int repair = 0;
            if (there && r->alone && r->sizes && !r->sizes[1]) {
                /* Only a truncated single-file edition of one known size.
                 * Leave links, longer files and complete images alone. */
                struct stat st;
                if (!lstat(dst, &st)) {
                    if (!S_ISREG(st.st_mode) || st.st_size >= r->sizes[0])
                        continue;
                    repair = 1;
                } else if (errno != ENOENT)
                    continue;
            } else if (there && access(dst, F_OK) == 0)
                continue;
            int had = p->nfiles;
            add(p, &fl[i], dst);
            if (p->nfiles > had)
                p->files[had].repair = repair;
            if (several && p->nfiles > had)
                brought |= 1u << (r->edition - 1);
            if (r->shared && p->nfiles > had && fl[i].inst < 0)
                p->files[had].keep = 1;
            if (pass && p->nfiles > had)
                p->rerelease = 1;
        }
        /* a sheet of the rule's that is in place already, without files it names (taken before 0.46.3, which
         * left them in the install folder): those files from there */
        if (!r->sub && !only && is_sheet(r->pattern)) {
            DIR *d = opendir(ddir);
            struct dirent *e;
            while (d && (e = readdir(d)))
                if (!fnmatch(r->pattern, e->d_name, FNM_CASEFOLD)) {
                    char sheet[PATHLEN + 300];
                    snprintf(sheet, sizeof sheet, "%s/%s", ddir, e->d_name);
                    sheet_tracks(p, sheet, NULL, ddir);
                }
            if (d)
                closedir(d);
        }
        for (int j = 0; j < nb; j++)
            free(bases[j]);
        free(bases);
    }
    if (keep)
        return;
    if (several) {
        /* complete with one edition or more, each that it brings files of whole: one that an install before left
         * unfinished is in no other's way */
        for (int k = 0; k < g->n; k++)
            if (g->r[k].alone && satisfied[k])
                alone |= 1u << (g->r[k].edition - 1);
        p->complete = brought != 0;
        for (int k = 0; k < g->n; k++) {
            const rule *r = &g->r[k];
            size_t n = strlen(p->missing);
            if (!r->need || satisfied[k] || !(brought & ~alone & 1u << (r->edition - 1)))
                continue;
            p->complete = 0;
            if (n + strlen(r->dest) + strlen(r->pattern) + 4 <= sizeof p->missing)
                snprintf(p->missing + n, sizeof p->missing - n, "%s%s%s%s", n ? ", " : "", r->dest,
                         *r->dest ? "/" : "", r->pattern);
        }
        return;
    }
    p->complete = 1;
    int needs = 0, any = 0;
    for (int k = 0; k < g->n; k++) {
        needs += g->r[k].need;
        any |= satisfied[k];
        if (g->r[k].need && !satisfied[k]) {
            p->complete = 0;
            if (strlen(p->missing) + strlen(g->r[k].pattern) + 3 < sizeof p->missing)
                snprintf(p->missing + strlen(p->missing), sizeof p->missing - strlen(p->missing), "%s%s",
                         *p->missing ? ", " : "", g->r[k].pattern);
        }
    }
    /* a game whose files are each enough alone (gibletto's ports: the arcade's or the disc's) is complete
     * with one of them, in the install folder or in place already; with none it is not (Pinedra
     * Collection said "All files are already in place." on a card without any, and the game did not
     * start) */
    for (int k = 0; !needs && !any && k < g->n; k++) {
        const rule *r = &g->r[k];
        char ddir[PATHLEN];
        snprintf(ddir, sizeof ddir, "%s%s%s", gdir, *r->dest ? "/" : "", r->dest);
        any = r->pattern && dst_has(ddir, r == PW64 ? r->as : r->pattern);
    }
    if (!needs && !any)
        p->complete = 0;
}

/* A game's CD music: GOG's CD image (a cue sheet and its BINARY file) cut by cdrip (cdrip.c) into
 * the game's music folder as trackNN.ogg, which its run.sh plays, while that folder has none. The
 * image goes into the staging folder with the game's files (unpacked from the setup file, or moved
 * out of the install folder), its music is cut after them, and it goes with the staging folder.
 * Quake (GOG's Quake: The Offering): game.gog with game.cue, tracks 2 to 11 (Trent Reznor's), the
 * mission packs' gamea.gog (Scourge of Armagon) and gamed.gog (Dissolution of Eternity), each into
 * its game's music folder, where QuakeSpasm plays trackNN.ogg.
 *
 * A CD image that holds the game's files (folders: Tomb Raider's GAME.GOG, DATA and FMV on its
 * data track) is staged the same way; its folders' files are read out of it into the game's
 * directory (cd_files), while the game lacks `have`, and a plan with it is complete. */
static const struct {
    const char *game, *cue, *bin, *dir, *way, *folders, *have;
} CDS[] = {
#include "gen/install_cds.inc"
#ifdef PND_OVERLAY
#include "overlay/install_cds.inc"
#endif
};

static void scan_cd(const char *root, const game_rules *g, const char *dir, inst_plan *p)
{
    for (size_t c = 0; c < sizeof CDS / sizeof CDS[0]; c++) {
        if (strcmp(CDS[c].game, g->game) || p->ncd == INST_CDS)
            continue;
        char mus[PATHLEN];
        char gd[PATHLEN];
        game_path(gd, sizeof gd, root, dir);
        snprintf(mus, sizeof mus, "%s%s%s", gd, *CDS[c].dir ? "/" : "", CDS[c].dir);
        if (CDS[c].folders) {
            char have[PATHLEN + 64];
            snprintf(have, sizeof have, "%s/%s", mus, CDS[c].have);
            if (!access(have, F_OK))
                return;                 /* taken out already (or installed from the folders) */
        } else if (dst_has(mus, "track[0-9][0-9].ogg"))
            return;                     /* cut already */
        for (int i = 0; i < nfl; i++) {
            const char *name = strrchr(fl[i].path, '/') + 1;
            if (strcasecmp(name, CDS[c].cue))
                continue;
            size_t pl = (size_t)(name - fl[i].path);
            int b = -1;
            for (int j = 0; j < nfl && b < 0; j++)
                if (!strncmp(fl[j].path, fl[i].path, pl) && !strchr(fl[j].path + pl, '/') &&
                    !strcasecmp(fl[j].path + pl, CDS[c].bin))
                    b = j;
            if (b < 0)
                continue;
            char dst[PATHLEN + 300];
            snprintf(dst, sizeof dst, "%s/install/.unpack/cd/%s", root, strrchr(fl[b].path, '/') + 1);
            add(p, &fl[b], dst);
            snprintf(dst, sizeof dst, "%s/install/.unpack/cd/%s", root, name);
            add(p, &fl[i], dst);
            snprintf(p->cd[p->ncd], sizeof p->cd[0], "%s", dst);
            snprintf(p->cdmusic[p->ncd], sizeof p->cdmusic[0], "%s", mus);
            p->cdfolders[p->ncd] = CDS[c].folders;
            if (CDS[c].folders)
                p->complete = 1, p->missing[0] = 0;
            p->cdrip[p->ncd++] = fl[b].size;
            p->rip += fl[b].size;
            p->total += fl[b].size;
            return;
        }
    }
}

const char *install_music_way(const char *game_id)
{
    for (size_t c = 0; c < sizeof CDS / sizeof CDS[0]; c++)
        if (!strcmp(CDS[c].game, game_id))
            return CDS[c].way;
    return NULL;
}

static int rm_tree(const char *p, const struct stat *st, int flag, struct FTW *f);

/* A folder at a USB drive's top that holds no game to install: MiSTer's own, and the consoles' and computers'
 * folders, which MiSTer takes at a drive's top as well as in games/. One of those drives held 83,000 files, 17 s to
 * read. Beside the names here every folder of the card's games/ is one, but for a folder of a game of ours */
static int usb_skip(const char *root, const char *name)
{
    static const char *const no[] = {
        "games", "config", "saves", "savestates", "screenshots", "wallpapers", "docs", "Scripts", "linux", "cifs",
        "cheats", "font", "Filters", "Filters_Audio", "Gamma", "Presets", "Shadow_Masks", "logos",
        "System Volume Information", "lost+found", "FOUND.000",
        "3DO", "Amiga", "Amiga500", "AmigaCD32", "Amstrad", "AO486", "Apple-II", "Arcadia", "Astrocade", "Atari2600",
        "Atari5200", "Atari7800", "Atari800", "AtariLynx", "AtariST", "C128", "C16", "C64", "CDi", "ColecoVision",
        "Coleco", "Dreamcast", "FDS", "GameBoy", "GameBoy2P", "GameGear", "GAMEBOY", "GB", "GBA", "GBA2P", "GBC", "Genesis",
        "hbmame", "Intellivision", "Jaguar", "MacPlus", "mame", "MegaCD", "MegaDrive", "MSX", "MSX1", "N64", "NeoGeo",
        "NeoGeo-CD", "NES", "NGP", "PC8801", "PCXT", "PokemonMini", "PSX", "S32X", "SAM", "Saturn", "SGB", "SMS",
        "SNES", "Spectrum", "SuperGrafx", "SuperVision", "TGFX16", "TGFX16-CD", "TI-99_4A", "TRS-80", "VC4000",
        "VECTREX", "VIC20", "WonderSwan", "WonderSwanColor", "X68000", "ZX81", "ZXNext",
    };
    if (strchr("._$", *name))
        return 1;
    for (size_t i = 0; i < sizeof no / sizeof no[0]; i++)
        if (!strcasecmp(name, no[i]))
            return 1;
    if (find(name))
        return 0;
    char p[PATHLEN + 300];
    struct stat st;
    snprintf(p, sizeof p, "%s/../games/%s", root, name);
    return !stat(p, &st) && S_ISDIR(st.st_mode);
}

/* What the USB drives hold, kept for a moment: Pinedra Collection asks for every game in a row (install_state), and a
 * drive's folders are read once for all of them. A folder with more than USB_FOLDER files is no game's, and is
 * left out whole */
#define USB_FOLDER 4000
#define USB_KEEP 3.0            /* seconds */
static struct usb_file { char *path; struct stat st; size_t top; } *ul;
static int nul, capul, ul_first;
static size_t ul_top;
static double mono(void);

static int usb_file(const char *p, const struct stat *st, int flag, struct FTW *f)
{
    (void)f;
    if (flag == FTW_D || flag == FTW_F)
        saw_add(1, p, st);
    if (flag != FTW_F)
        return 0;
    if (nul - ul_first >= USB_FOLDER)
        return 1;
    if (nul == capul)
        ul = realloc(ul, (size_t)(capul = capul ? capul * 2 : 256) * sizeof *ul);
    ul[nul].path = strdup(p), ul[nul].st = *st, ul[nul++].top = ul_top;
    return 0;
}

static void usb_collect(const char *root)
{
    static double read_at = -1;
    usb_find(root);
    if (read_at < 0 || mono() - read_at > USB_KEEP) {
        while (nul)
            free(ul[--nul].path);
        saw_reset(1);
        for (int i = 0; i < nusb; i++) {
            struct stat top;
            if (!stat(usb[i].path, &top))
                saw_add(1, usb[i].path, &top);
            ul_top = strlen(usb[i].path);
            DIR *d = opendir(usb[i].path);
            struct dirent *e;
            while (d && (e = readdir(d))) {
                char p[PATHLEN];
                struct stat st;
                if (snprintf(p, sizeof p, "%s/%s", usb[i].path, e->d_name) >= (int)sizeof p || lstat(p, &st))
                    continue;
                ul_first = nul;
                if (S_ISREG(st.st_mode))
                    usb_file(p, &st, FTW_F, NULL);
                else if (S_ISDIR(st.st_mode) && !usb_skip(root, e->d_name) && nftw(p, usb_file, 16, FTW_PHYS))
                    while (nul > ul_first)
                        free(ul[--nul].path);
            }
            if (d)
                closedir(d);
        }
        read_at = mono();
    }
    for (int i = 0; i < nul; i++) {
        cur_top = ul[i].top;
        collect(ul[i].path, &ul[i].st, FTW_F, NULL);
    }
}

static void collect_all(const char *root)
{
    char inst[PATHLEN];
    if (held && held_have)
        return;
    held_have = held;
    snprintf(inst, sizeof inst, "%s/install", root);
    mkdir(inst, 0755);
    if (atomic_load(&iprog.state) != 1) {
        /* what an interrupted unpack left */
        char stage[PATHLEN];
        snprintf(stage, sizeof stage, "%s/.unpack", inst);
        nftw(stage, rm_tree, 16, FTW_DEPTH | FTW_PHYS);
    }
    nfl = 0;
    for (int i = 0; i < nvl; i++)
        free(vl[i].path);
    nvl = 0;
    cur_top = strlen(inst);
    saw_reset(0);
    saw_at = time(NULL);
    cur_saw = 1;
    nftw(inst, collect, 16, FTW_PHYS);
    cur_saw = 0;
    usb_collect(root);
    collect_setups();
}

static int chdman_path(char *tool, size_t cap)
{
    snprintf(tool, cap, "%s/chdman", tools);
    if (access(tool, X_OK))
        snprintf(tool, cap, "/media/fat/Scripts/.config/disctools/bin/chdman");
    return !access(tool, X_OK);
}

/* Classify a likely CD CHD without unpacking the game or touching the staged source. */
static int tr1_chd_probe(const char *path, const struct stat *st)
{
    static struct {
        char path[PATHLEN];
        struct timespec changed, modified;
        off_t size;
        int matched;
    } cache[16];
    static unsigned next;
    char tool[PATHLEN];
    if (!chdman_path(tool, sizeof tool))
        return 0;
    for (size_t i = 0; i < sizeof cache / sizeof cache[0]; i++)
        if (cache[i].size == st->st_size && !strcmp(cache[i].path, path) &&
            cache[i].modified.tv_sec == st->st_mtim.tv_sec && cache[i].modified.tv_nsec == st->st_mtim.tv_nsec &&
            cache[i].changed.tv_sec == st->st_ctim.tv_sec && cache[i].changed.tv_nsec == st->st_ctim.tv_nsec)
            return cache[i].matched;

    unsigned char header[64];
    FILE *in = fopen(path, "rb");
    if (!in)
        return 0;
    int valid = fread(header, 1, sizeof header, in) == sizeof header &&
                !memcmp(header, "MComprHD", 8) && !header[12] && !header[13] && !header[14];
    fclose(in);
    if (!valid || header[15] < 3 || header[15] > 5)
        return 0;
    int modern = header[15] == 5;
    if (modern && memcmp(header + 60, "\x00\x00\x09\x90", 4)) /* CD units are 2448 bytes */
        return 0;
    uint64_t length = 0;
    int offset = modern ? 32 : 28;
    for (int i = 0; i < 8; i++)
        length = (length << 8) | header[offset + i];
    if (length < 17 * 2448 || length % 2448)
        return 0;
    const uint64_t limit = 1024 * 2448;
    char bytes[32];
    snprintf(bytes, sizeof bytes, "%llu", (unsigned long long)(length < limit ? length : limit));
    char tmp[] = "/tmp/pnd-tr1-disc-XXXXXX";
    int fd = mkstemp(tmp);
    if (fd < 0)
        return 0;
    close(fd);
    char *argv[] = { tool, "extractraw", "-i", (char *)path, "-o", tmp, "-f", "-ib", bytes, NULL };
    posix_spawn_file_actions_t fa;
    int result = posix_spawn_file_actions_init(&fa);
    pid_t pid;
    if (!result) {
        result = posix_spawn_file_actions_addopen(&fa, 1, "/dev/null", O_WRONLY, 0);
        if (!result)
            result = posix_spawn_file_actions_adddup2(&fa, 1, 2);
        if (!result)
            result = posix_spawn(&pid, tool, &fa, NULL, argv, environ);
        posix_spawn_file_actions_destroy(&fa);
    }
    int status = 0, checked = 0, matched = 0;
    if (!result) {
        pid_t got = 0;
        for (int i = 0; i < 480 && got == 0; i++) {
            got = waitpid(pid, &status, WNOHANG);
            if (got < 0 && errno == EINTR)
                got = 0;
            if (!got)
                usleep(25000);
        }
        if (!got) {
            kill(pid, SIGKILL);
            while (waitpid(pid, NULL, 0) < 0 && errno == EINTR)
                ;
        }
        checked = got == pid && WIFEXITED(status) && WEXITSTATUS(status) == 0;
        if (checked)
            matched = tr1psx_is_raw_probe(tmp);
    }
    unlink(tmp);
    if (checked) {
        unsigned n = next++ % (sizeof cache / sizeof cache[0]);
        snprintf(cache[n].path, sizeof cache[n].path, "%s", path);
        cache[n].changed = st->st_ctim;
        cache[n].modified = st->st_mtim;
        cache[n].size = st->st_size;
        cache[n].matched = matched;
    }
    return matched;
}

static void scan_tr1psx_dir(const char *folder, inst_plan *p)
{
    char path[PATHLEN];
    DIR *d = opendir(folder);
    if (!d)
        return;
    struct dirent *e;
    while ((e = readdir(d))) {
        const char *ext = strrchr(e->d_name, '.');
        if (!ext)
            continue;
        int chd = !strcasecmp(ext, ".chd");
        if (!chd && strcasecmp(ext, ".cue"))
            continue;
        struct stat st;
        int n = snprintf(path, sizeof path, "%s/%s", folder, e->d_name);
        if (n < 0 || (size_t)n >= sizeof path || lstat(path, &st) || !S_ISREG(st.st_mode))
            continue;
        if (!(chd ? tr1_chd_probe(path, &st) : st.st_size <= 128 * 1024 && tr1psx_is_cue(path)))
            continue;
        if (!strncmp(e->d_name, "._", 2))
            continue;
        if (*p->ps1_image) {
            p->ps1_multiple = 1;
            break;
        }
        snprintf(p->ps1_image, sizeof p->ps1_image, "%s", path);
        /* The USA disc's WAVs and raw videos, plus the temporary BIN for CHD. */
        p->unpack += (chd ? 1450ll : 700ll) << 20;
    }
    closedir(d);
}

static void scan_tr1psx(const char *root, inst_plan *p)
{
    char folder[PATHLEN];
    snprintf(folder, sizeof folder, "%s/install", root);
    scan_tr1psx_dir(folder, p);
    if (!p->ps1_multiple) {
        snprintf(folder, sizeof folder, "%s/install/openlara-ps1", root);
        scan_tr1psx_dir(folder, p);
    }
    /* a USB drive's, when the card has none */
    for (int i = 0; i < nusb && !*p->ps1_image; i++) {
        scan_tr1psx_dir(usb[i].path, p);
        snprintf(folder, sizeof folder, "%s/openlara-ps1", usb[i].path);
        if (!p->ps1_multiple)
            scan_tr1psx_dir(folder, p);
    }
}

/* The languages the plan's files from setup files come in: for each such file the other languages its
 * setup file holds it in (the variants of its path) and the one the listing was made for, which is the
 * plain path's, in the order of their names. None without a file that has a variant. */
static void plan_languages(inst_plan *p)
{
    p->nlang = 0;
    snprintf(p->language, sizeof p->language, "%s", gog_lang);
    for (int v = 0; v < nvl; v++) {
        int hit = 0;
        for (int i = 0; i < p->nfiles && !hit; i++)
            hit = p->files[i].inst >= 0 && !strcmp(p->inst[p->files[i].inst], setups[vl[v].inst].path)
                  && !strcmp(p->files[i].src, vl[v].path);
        if (!hit)
            continue;
        if (!p->nlang)
            snprintf(p->lang[p->nlang++], sizeof p->lang[0], "%s", gog_lang);
        int have = 0;
        for (int j = 0; j < p->nlang; j++)
            have |= !strcmp(p->lang[j], vl[v].lang);
        if (!have && p->nlang < INST_LANGS)
            snprintf(p->lang[p->nlang++], sizeof p->lang[0], "%s", vl[v].lang);
    }
    /* by their names: the same order whichever is taken, for a choice that steps through them */
    qsort(p->lang, (size_t)p->nlang, sizeof p->lang[0], (int (*)(const void *, const void *))strcmp);
}

/* A language a setup file has a file of the game's in, while it has none in the language asked for:
 * every one of the path's files is another language's (no plain path beside the variants). NULL when
 * the language asked for is there wherever there is a choice. */
static const char *other_language(const game_rules *g)
{
    for (int v = 0; v < nvl; v++) {
        const char *name = strrchr(vl[v].path, '/');
        name = name ? name + 1 : vl[v].path;
        int wanted = 0;
        for (int k = 0; k < g->n && !wanted; k++)
            wanted = !g->r[k].sub && g->r[k].pattern && !fnmatch(g->r[k].pattern, name, FNM_CASEFOLD);
        if (!wanted)
            continue;
        int plain = 0;
        for (int i = 0; i < nfl && !plain; i++)
            plain = fl[i].inst == vl[v].inst && fl[i].inner && !strcmp(fl[i].inner, vl[v].path);
        if (!plain)
            return vl[v].lang;
    }
    return NULL;
}

int install_changed(const char *root)
{
    typeof(usb) was;
    int n = nusb;
    memcpy(was, usb, sizeof was);
    usb_find(root);
    if (!saw_at || n != nusb)
        return 1;
    for (int i = 0; i < nusb; i++)
        if (was[i].dev != usb[i].dev || was[i].ino != usb[i].ino)
            return 1;
    for (int l = 0; l < 2; l++)
        for (int i = 0; i < nsaw[l]; i++) {
            const struct saw *s = &saw[l][i];
            struct stat st;
            /* (a folder changed in the seconds of the reading itself: a change after it can have the same time) */
            if (lstat(s->path, &st) || st.st_mtim.tv_sec != s->m.tv_sec || st.st_mtim.tv_nsec != s->m.tv_nsec ||
                (!s->dir && (long long)st.st_size != s->size) || (s->dir && s->m.tv_sec >= saw_at - 3))
                return 1;
        }
    return 0;
}

void install_hold(void) { held = 1; }

void install_release(void)
{
    held = 0;
    collect_drop();
}

void install_scan(const char *root, const char *game_id, const char *dir, inst_plan *p)
{
    memset(p, 0, sizeof *p);
    const game_rules *g = find(game_id);
    collect_all(root);
    const char *other = g ? other_language(g) : NULL;
    if (other) {
        /* the setup file lacks the language asked for: the first it has, and its listing anew */
        char lang[sizeof gog_lang];
        snprintf(lang, sizeof lang, "%s", other);
        install_language(lang);
        collect_drop();
        collect_all(root);
    }
    for (int k = 0; k < nsetups; k++)
        if (!setups[k].ok && !access(setups[k].path, F_OK))
            p->unreadable++;
    if (g) {
        scan_game(root, g, dir, p, NULL, 0);
        scan_cd(root, g, dir, p);
        if (!strcmp(game_id, "openlara")) {
            game_path(p->openlara_dest, sizeof p->openlara_dest, root, dir);
            scan_tr1psx(root, p);
        }
        plan_languages(p);
    }
    collect_free();
}

void install_add(const char *root, const char *game_id, const char *dir, const char *name, inst_plan *p,
                 int whole)
{
    const game_rules *g = find(game_id);
    if (!g || (!p->ninst && !whole))
        return;
    collect_all(root);
    int before = p->nfiles;
    for (int k = 0; k < p->ninst; k++)
        scan_game(root, g, dir, p, p->inst[k], 1);
    if (whole) {
        /* its files from anywhere in the install folder, when they make it whole */
        inst_plan q;
        memset(&q, 0, sizeof q);
        scan_game(root, g, dir, &q, NULL, 0);
        if (q.complete && q.nfiles)
            scan_game(root, g, dir, p, NULL, 1);
        install_free(&q);
    }
    if (p->nfiles > before) {
        scan_cd(root, g, dir, p);       /* a pack's own CD image (Quake's in GOG's setup file) */
        if (strlen(p->also) + strlen(name) + 3 < sizeof p->also)
            snprintf(p->also + strlen(p->also), sizeof p->also - strlen(p->also), "%s%s", *p->also ? ", " : "", name);
    }
    collect_free();
}

void install_free(inst_plan *p)
{
    free(p->files);
    memset(p, 0, sizeof *p);
}

/* ---- unpacking and moving ------------------------------------------------------------------ */

static double mono(void)
{
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return ts.tv_sec + ts.tv_nsec / 1e9;
}

static void mkdirs(const char *path)
{
    char p[PATHLEN];
    snprintf(p, sizeof p, "%s", path);
    for (char *s = p + 1; *s; s++)
        if (*s == '/') {
            *s = 0;
            mkdir(p, 0755);
            *s = '/';
        }
}

/* SRC to DST; counted: its bytes into the progress (a loose file of the install folder: a file a setup
 * file unpacked was counted by the unpacking already, and counted again it took the progress past the
 * total, "91 of 64 MB" for Doom from GOG's setup file into a data folder on a USB drive) */
static int copy(const char *src, const char *dst, int counted, long long repair_size)
{
    FILE *in = fopen(src, "rb"), *out = NULL;
    char tmp[INST_PATH + 16];
    if (in && repair_size) {
        snprintf(tmp, sizeof tmp, "%s.XXXXXX", dst);
        int fd = mkstemp(tmp);
        if (fd >= 0 && !(out = fdopen(fd, "wb"))) {
            close(fd);
            unlink(tmp);
        }
    } else if (in)
        out = fopen(dst, "wb");
    if (!out) {
        if (in)
            fclose(in);
        return 0;
    }
    static char buf[1 << 20];
    size_t n;
    int ok = 1;
    while ((n = fread(buf, 1, sizeof buf, in)) > 0) {
        if (fwrite(buf, 1, n, out) != n) {
            ok = 0;
            break;
        }
        if (counted)
            atomic_fetch_add(&iprog.done, (long long)n);
    }
    if (ferror(in))                     /* (a USB drive pulled out: not the file's end) */
        ok = 0;
    fclose(in);
    ok = fclose(out) == 0 && ok;
    if (repair_size) {
        /* Recheck both ends after the copy. A failed read or a drive removed
         * during the copy must leave the previous file available for retry. */
        struct stat st;
        if (ok && !stat(tmp, &st)) {
            if (st.st_size != repair_size)
                errno = EIO;
            else if (!lstat(dst, &st)) {
                if (!S_ISREG(st.st_mode) || st.st_size >= repair_size)
                    errno = EEXIST;
                else if (rename(tmp, dst) == 0)
                    return 1;
            }
        }
        int err = errno ? errno : EIO;
        unlink(tmp);
        errno = err;
        return 0;
    }
    if (!ok)
        unlink(dst);
    return ok;
}

static int rm_tree(const char *p, const struct stat *st, int flag, struct FTW *f)
{
    (void)st, (void)f;
    if (flag == FTW_DP)
        rmdir(p);
    else
        unlink(p);
    return 0;
}

static int rm_empty(const char *p, const struct stat *st, int flag, struct FTW *f)
{
    (void)st;
    if (flag == FTW_DP && f->level > 0)
        rmdir(p);       /* fails, harmlessly, on a directory that is not empty */
    return 0;
}

/* a path below dir, each component looked up in any case (innoextract writes a directory in the
 * case of the first file it unpacks into it) */
static int resolve_ci(const char *dir, const char *rel, char *out, size_t n)
{
    char cur[PATHLEN], part[256];
    snprintf(cur, sizeof cur, "%s", dir);
    while (*rel) {
        size_t l = strcspn(rel, "/");
        if (l >= sizeof part)
            return 0;
        memcpy(part, rel, l);
        part[l] = 0;
        rel += l + (rel[l] == '/');
        DIR *d = opendir(cur);
        if (!d)
            return 0;
        struct dirent *e;
        int ok = 0;
        while ((e = readdir(d)))
            if (!strcasecmp(e->d_name, part)) {
                strncat(cur, "/", sizeof cur - strlen(cur) - 1);
                strncat(cur, e->d_name, sizeof cur - strlen(cur) - 1);
                ok = 1;
                break;
            }
        closedir(d);
        if (!ok)
            return 0;
    }
    snprintf(out, n, "%s", cur);
    return 1;
}

/* Demos Config downloads onto the MiSTer when the player asks for one. Their terms allow a copy for
 * one's own non-commercial use but not bundling with another product, so no package holds them. The
 * archive is checked by its SHA-256, which matters more than the connection's certificate: the
 * MiSTer's curl has no certificates of its own, Downloader's are used when they are there, else
 * none. Sources and sums as game-data-packager's. */
typedef struct {
    const char *game, *url, *host, *sha256, *dir;   /* dir: the archive's folder its files lie in */
    long long size;
    struct {
        const char *name, *as;                      /* as: the name in the game's directory */
        long long size;
    } files[6];
    const char *lha;    /* the download a zip with this LHA archive in it (lha unpacks it), else a .tar.gz */
    long long skip;     /* a .tar.gz after this many bytes (an installer's shell script before it) */
    const char *zip;    /* the download a zip with this zip in it (the files are in the inner one) */
    const char *zip2;   /* the inner zip comes in two files: this one is put behind `zip` */
    long long tree;     /* the download (a zip, a .tar.gz, or a file alone: `as`) is its folder `dir` whole, in
                         * its own layout: its files' bytes in all, extra[]'s too (files[] empty; the job
                         * lists them once they are unpacked) */
    int full;           /* the full game (freeware), not a demo: Get the game */
    const char *part;   /* a .tar.gz's tree: only this path of it (below `dir`, kept), else `dir` whole */
    struct {
        const char *url, *sha256, *as;              /* as: its place below the tree's folder */
        long long size;
    } extra[8];         /* files downloaded one by one beside a tree's (GLExcess's soundtrack) */
    const char *as;     /* a tree's download no archive but a file alone: its place below the tree's folder, as
                         * extra[]'s (Voodoo Lights's textures, loose files with no archive that holds them) */
} demo_src;

static const demo_src DEMOS[] = {
#include "gen/install_downloads.inc"
#ifdef PND_OVERLAY
#include "overlay/install_demos.inc"
#endif
};
#define NDEMOS (int)(sizeof DEMOS / sizeof DEMOS[0])

static const demo_src *find_demo(const char *game_id)
{
    for (int i = 0; i < NDEMOS; i++)
        if (!strcmp(DEMOS[i].game, game_id))
            return &DEMOS[i];
    return NULL;
}

/* a second download in the same job: the entry `with`, fetched behind the entry `game`, its files into the same
 * game folder (Sunstreak's two editions, a zip each). For entries whose files are listed (no tree).
 * demo_with: an entry's second download, NULL without */
static const struct { const char *game, *with; } DEMO_WITH[] = { { "sunstreak", "sunstreak-hd" } };

static const demo_src *demo_with(const demo_src *d)
{
    for (size_t i = 0; d && i < sizeof DEMO_WITH / sizeof DEMO_WITH[0]; i++)
        if (!strcmp(DEMO_WITH[i].game, d->game))
            return find_demo(DEMO_WITH[i].with);
    return NULL;
}

const char *install_demo(const char *game_id, long long *size)
{
    const demo_src *d = find_demo(game_id);
    if (d && size) {
        const demo_src *w = demo_with(d);
        *size = d->size + (w ? w->size : 0);
        for (int i = 0; d->extra[i].url; i++)
            *size += d->extra[i].size;      /* the files downloaded beside it (GLExcess's soundtrack) */
    }
    return d ? d->host : NULL;
}

int install_demo_full(const char *game_id)
{
    const demo_src *d = find_demo(game_id);
    return d && d->full;
}

long long install_demo_space(const char *game_id, long long *final)
{
    const demo_src *d = find_demo(game_id), *w = demo_with(d);
    long long f = d ? d->tree : 0;
    for (int i = 0; d && d->files[i].name; i++)
        f += d->files[i].size;
    for (int i = 0; w && w->files[i].name; i++)
        f += w->files[i].size;
    if (final)
        *final = f;
    if (!d)
        return 0;
    /* an installer's .tar.gz copied out of the download, or a zip's LHA archive (about the
     * download's size), beside the download, then beside the files that come out of it; a second
     * download as if both lay there at once (they follow each other: a little more than needed) */
    long long two = 2 * d->size, one = d->size + (w ? w->size : 0) + f;
    return d->skip || d->lha || d->zip || d->tree ? (two > one ? two : one) : one;
}

int install_size_mb(const char *game_id)
{
    static const struct { const char *id; int mb; } S[] = {
#include "gen/install_sizes.inc"
#ifdef PND_OVERLAY
#include "overlay/install_sizes.inc"
#endif
    };
    for (size_t i = 0; i < sizeof S / sizeof S[0]; i++)
        if (!strcmp(S[i].id, game_id))
            return S[i].mb;
    return 0;
}

static inst_plan *job;
static const demo_src *job_demo;    /* the job downloads this demo first */
static char job_gdir[PATHLEN];      /* its game's folder (a whole folder's download: tree_list) */
static char job_root[PATHLEN];
static _Atomic pid_t child;     /* innoextract or curl while it runs */

void install_abort(void)
{
    pid_t p = atomic_exchange(&child, 0);
    if (p > 0) {
        kill(p, SIGTERM);
        waitpid(p, NULL, 0);
    }
}

static int fail(const char *fmt, const char *what)
{
    snprintf(iprog.error, sizeof iprog.error, fmt, what, strerror(errno));
    atomic_store(&iprog.state, 3);
    return 0;
}

/* innoextract's output: the last percentage and the files it names */
static void progress_line(char *l, long long base, long long bytes, int *files)
{
    char *e;
    while ((e = strstr(l, "\033[K")))
        memmove(e, e + 3, strlen(e + 3) + 1);
    char *q = strstr(l, " - \"");
    if (q) {
        q += 4;
        char *end = strchr(q, '"');
        if (end) {
            *end = 0;
            const char *b = strrchr(q, '/');
            snprintf(iprog.current, sizeof iprog.current, "%.255s", b ? b + 1 : q);
            atomic_store(&iprog.file, ++*files);
        }
        return;
    }
    char *pc = strchr(l, '%'), *br = strrchr(l, ']');
    if (pc && br && br < pc) {
        double v = atof(br + 1);
        if (v >= 0 && v <= 100)
            atomic_store(&iprog.done, base + (long long)(bytes * v / 100));
    }
}

/* 7zr's progress (-bsp1): "NN%" and the file it is at, the line redrawn with backspaces */
static void progress_7z(char *l, long long base, long long bytes, int *files)
{
    char *pc = strchr(l, '%');
    if (!pc)
        return;
    char *s = pc;
    while (s > l && s[-1] >= '0' && s[-1] <= '9')
        s--;
    int v = atoi(s);
    if (s < pc && v >= 0 && v <= 100)
        atomic_store(&iprog.done, base + bytes * v / 100);
    char *dash = strstr(pc, " - ");
    if (dash && dash[3]) {
        const char *b = strrchr(dash + 3, '/');
        snprintf(iprog.current, sizeof iprog.current, "%.255s", b ? b + 1 : dash + 3);
        atomic_store(&iprog.file, ++*files);
    }
}

/* the plan's files from one setup file (or 7-Zip archive) into the staging directory */
/* innoextract can leave its progress line unchanged while writing a large selected file. */
static long long observed_unpack(int setup, const char *stage)
{
    long long done = 0;
    for (int i = 0; i < job->nfiles; i++) {
        const inst_file *f = &job->files[i];
        if (f->inst != setup)
            continue;
        char path[PATHLEN];
        struct stat st;
        if (resolve_ci(stage, f->src, path, sizeof path) && !stat(path, &st))
            done += st.st_size < f->size ? st.st_size : f->size;
    }
    return done;
}

static int unpack(int k, const char *stage)
{
    int n = 0;
    long long bytes = 0;
    for (int i = 0; i < job->nfiles; i++)
        if (job->files[i].inst == k)
            n++, bytes += job->files[i].size;
    char **argv = calloc((size_t)(2 * n + 12), sizeof *argv), **keep = calloc((size_t)n + 1, sizeof *keep);
    int nk = 0;
    char exe[PATHLEN], out[PATHLEN + 4];
    int sz = setups_arch(job->inst[k]);
    snprintf(exe, sizeof exe, "%s/%s", tools, sz ? "7zr" : "innoextract");
    int a = 0;
    argv[a++] = exe;
    if (sz) {
        /* 7zr: the files by their paths inside (no wildcards: -spd), into the staging folder */
        snprintf(out, sizeof out, "-o%s", stage);
        argv[a++] = "x", argv[a++] = "-y", argv[a++] = "-bsp1", argv[a++] = "-bso0", argv[a++] = "-spd";
        argv[a++] = out;
        argv[a++] = job->inst[k];
        for (int i = 0; i < job->nfiles; i++)
            if (job->files[i].inst == k)
                argv[a++] = job->files[i].src;
    } else {
        argv[a++] = "-p1";
        argv[a++] = "--default-language";
        argv[a++] = *job->language ? job->language : gog_lang;
        argv[a++] = "-d";
        argv[a++] = (char *)stage;
        /* each file by its whole path inside (a leading /: no suffix matches) */
        for (int i = 0; i < job->nfiles; i++)
            if (job->files[i].inst == k) {
                char *pth = malloc(strlen(job->files[i].src) + 2);
                sprintf(pth, "/%s", job->files[i].src);
                keep[nk++] = pth;
                argv[a++] = "-I";
                argv[a++] = pth;
            }
        argv[a++] = job->inst[k];
    }
    argv[a] = NULL;
    const char *b = strrchr(job->inst[k], '/');
    snprintf(iprog.current, sizeof iprog.current, "%.255s", b ? b + 1 : job->inst[k]);
    long long base = atomic_load(&iprog.done);
    int pfd[2];
    if (pipe(pfd)) {
        free(argv);
        return fail("Couldn't start the unpacker (%s): %s", exe);
    }
    fcntl(pfd[0], F_SETFL, O_NONBLOCK);
    posix_spawn_file_actions_t fa;
    posix_spawn_file_actions_init(&fa);
    posix_spawn_file_actions_adddup2(&fa, pfd[1], 1);
    posix_spawn_file_actions_adddup2(&fa, pfd[1], 2);
    posix_spawn_file_actions_addclose(&fa, pfd[0]);
    pid_t pid;
    int r = posix_spawn(&pid, exe, &fa, NULL, argv, NULL);
    posix_spawn_file_actions_destroy(&fa);
    close(pfd[1]);
    free(argv);
    for (int i = 0; i < nk; i++)
        free(keep[i]);
    free(keep);
    if (r) {
        close(pfd[0]);
        errno = r;
        return fail("Couldn't start the unpacker (%s): %s", exe);
    }
    atomic_store(&child, pid);
    atomic_store(&iprog.file, 0);
    int status = 0, files = 0;
    long long high = base;
    double checked = -1;
    char buf[4096], line[1024];
    size_t ll = 0;
    for (;;) {
        pid_t w = waitpid(pid, &status, WNOHANG);
        ssize_t got;
        while ((got = read(pfd[0], buf, sizeof buf)) > 0)
            for (ssize_t i = 0; i < got; i++) {
                if (buf[i] == '\r' || buf[i] == '\n' || (sz && buf[i] == '\b')) {
                    line[ll] = 0;
                    if (sz)
                        progress_7z(line, base, bytes, &files);
                    else
                        progress_line(line, base, bytes, &files);
                    ll = 0;
                } else if (ll < sizeof line - 1) {
                    line[ll++] = buf[i];
                }
            }
        if (w < 0 || w == pid)
            break;                      /* done, or install_abort took it */
        if (*job->ps1_image) {
            double now = mono();
            if (now - checked >= 0.5) {
                long long observed = base + observed_unpack(k, stage);
                if (observed > high)
                    high = observed;
                checked = now;
            }
            long long reported = atomic_load(&iprog.done);
            if (reported > high)
                high = reported;
            else
                atomic_store(&iprog.done, high);
        }
        usleep(100 * 1000);
    }
    close(pfd[0]);
    atomic_store(&child, 0);
    atomic_store(&iprog.done, base + bytes);
    if (!WIFEXITED(status) || WEXITSTATUS(status)) {
        errno = EIO;
        return fail("Couldn't unpack %s (%s)", iprog.current);
    }
    return 1;
}

/* a program (found on PATH) to its end, install_abort's child meanwhile; while it runs, the size of
 * the file grow (a download) is the progress, at most max. 1 when it ended with 0 */
static long long grow_base;     /* run's gauge: bytes before the growing file's (one download of several) */
static int run(char *const argv[], const char *grow, long long max)
{
    pid_t pid;
    int r = posix_spawnp(&pid, argv[0], NULL, NULL, argv, environ);
    if (r) {
        errno = r;
        return 0;
    }
    atomic_store(&child, pid);
    int status = 0;
    pid_t w;
    for (;;) {
        w = waitpid(pid, &status, WNOHANG);
        struct stat st;
        if (grow && stat(grow, &st) == 0)
            atomic_store(&iprog.done, grow_base + (st.st_size < max ? (long long)st.st_size : max));
        if (w < 0 || w == pid)
            break;
        usleep(100 * 1000);
    }
    atomic_store(&child, 0);
    if (w < 0 || !WIFEXITED(status) || WEXITSTATUS(status)) {
        errno = w < 0 ? ECANCELED : EIO;    /* install_abort took it, or it failed */
        return 0;
    }
    return 1;
}

/* a demo downloaded, checked and unpacked into the staging directory, where its files' sources are;
 * before: the bytes the job has downloaded already (a second download's gauge goes on from the first's) */
static int fetch_one(const char *stage, const demo_src *d, long long before)
{
    char dir[PATHLEN], arch[PATHLEN + 64], names[6][256];
    snprintf(dir, sizeof dir, "%s/demo", stage);
    mkdirs(dir);
    mkdir(dir, 0755);
    snprintf(arch, sizeof arch, "%s/%s", dir, strrchr(d->url, '/') + 1);
    atomic_store(&iprog.phase, 2);
    snprintf(iprog.current, sizeof iprog.current, "%s", d->host);
    const char *pem = install_cacert();
    char *get[12];
    int a = 0;
    get[a++] = "curl";
    get[a++] = "-fsSL";
    get[a++] = "--retry";
    get[a++] = "2";
    if (pem) {
        get[a++] = "--cacert";
        get[a++] = (char *)pem;
    } else {
        get[a++] = "-k";
    }
    get[a++] = "-o";
    get[a++] = arch;
    get[a++] = (char *)d->url;
    get[a] = NULL;
    grow_base = before;
    int got = run(get, arch, d->size);
    grow_base = 0;
    if (!got)
        return fail("Couldn't download the demo from %s (%s)", d->host);
    char cmd[PATHLEN + 96], sum[80] = "";
    snprintf(cmd, sizeof cmd, "sha256sum '%s'", arch);
    FILE *p = popen(cmd, "r");
    if (p) {
        if (!fgets(sum, sizeof sum, p))
            sum[0] = 0;
        pclose(p);
    }
    if (strncmp(sum, d->sha256, 64)) {
        snprintf(iprog.error, sizeof iprog.error, "The file from %s isn't the expected demo (checksum mismatch)",
                 d->host);
        atomic_store(&iprog.state, 3);
        return 0;
    }
    atomic_store(&iprog.done, before + d->size);
    atomic_store(&iprog.phase, 0);
    if (d->skip) {
        /* the .tar.gz behind the installer's script, into a file of its own */
        char tgz[PATHLEN + 80];
        snprintf(tgz, sizeof tgz, "%s.tar.gz", arch);
        FILE *in = fopen(arch, "rb"), *out = fopen(tgz, "wb");
        int ok = in && out && fseek(in, d->skip, SEEK_SET) == 0;
        static char buf[1 << 20];
        size_t n;
        while (ok && (n = fread(buf, 1, sizeof buf, in)) > 0)
            ok = fwrite(buf, 1, n, out) == n;
        ok = ok && !ferror(in);
        if (in)
            fclose(in);
        if (out && fclose(out))
            ok = 0;
        unlink(arch);
        if (!ok)
            return fail("Couldn't unpack the demo from %s: %s", d->host);
        snprintf(arch, sizeof arch, "%s", tgz);
    }
    char *un[16];
    a = 0;
    if (d->tree) {
        /* its folder whole (a .tar.gz: its part), then the files beside it; the job lists them all
         * (tree_list) */
        size_t ul = strlen(d->url);
        if (d->as) {
            /* a file alone: into its place in the folder, as extra[]'s go */
            char to[PATHLEN + 256];
            snprintf(to, sizeof to, "%s/%s/%s", dir, d->dir, d->as);
            mkdirs(to);
            if (rename(arch, to) != 0)
                return fail("Couldn't unpack the game from %s: %s", d->host);
        } else if (ul > 7 && !strcmp(d->url + ul - 7, ".tar.gz")) {
            char *tx[] = { "tar", "-b", "2048", "-xzf", arch, "--no-same-owner", "-C", dir,
                           (char *)(d->part ? d->part : d->dir), NULL };
            if (!run(tx, NULL, 0))
                return fail("Couldn't unpack the game from %s: %s", d->host);
        } else {
            char pat[256];
            snprintf(pat, sizeof pat, "%s/*", d->dir);
            char *uz[] = { "unzip", "-o", "-q", arch, pat, "-d", dir, NULL };
            if (!run(uz, NULL, 0))
                return fail("Couldn't unpack the game from %s: %s", d->host);
        }
        unlink(arch);
        long long base = before + d->size;
        for (int i = 0; d->extra[i].url; i++) {
            char to[PATHLEN + 256];
            snprintf(to, sizeof to, "%s/%s/%s", dir, d->dir, d->extra[i].as);
            mkdirs(to);
            atomic_store(&iprog.phase, 2);
            get[a = 4 + (access(pem, R_OK) == 0 ? 2 : 1)] = "-o";
            get[a + 1] = to;
            get[a + 2] = (char *)d->extra[i].url;
            get[a + 3] = NULL;
            grow_base = base;
            int ok = run(get, to, d->extra[i].size);
            grow_base = 0;
            if (!ok)
                return fail("Couldn't download a file from %s (%s)", d->host);
            snprintf(cmd, sizeof cmd, "sha256sum '%s'", to);
            sum[0] = 0;
            if ((p = popen(cmd, "r"))) {
                if (!fgets(sum, sizeof sum, p))
                    sum[0] = 0;
                pclose(p);
            }
            if (strncmp(sum, d->extra[i].sha256, 64)) {
                snprintf(iprog.error, sizeof iprog.error, "A file from %s isn't the expected one (checksum mismatch)",
                         d->host);
                atomic_store(&iprog.state, 3);
                return 0;
            }
            base += d->extra[i].size;
            atomic_store(&iprog.done, base);
        }
        atomic_store(&iprog.phase, 0);
        return 1;
    }
    if (d->lha) {
        /* the LHA archive out of the zip (the MiSTer's unzip), then its files (lha, build.sh) */
        char inner[PATHLEN + 64], exe[PATHLEN], opt[PATHLEN + 16];
        snprintf(inner, sizeof inner, "%s/%s", dir, d->lha);
        char *uz[] = { "unzip", "-o", "-q", arch, (char *)d->lha, "-d", dir, NULL };
        if (!run(uz, NULL, 0))
            return fail("Couldn't unpack the demo from %s: %s", d->host);
        unlink(arch);
        snprintf(exe, sizeof exe, "%s/lha", tools);
        snprintf(opt, sizeof opt, "-xqfw=%s", dir);
        un[a++] = exe;
        un[a++] = opt;
        un[a++] = inner;
        for (int i = 0; d->files[i].name; i++)
            un[a++] = (char *)d->files[i].name;
        un[a] = NULL;
        if (!run(un, NULL, 0))
            return fail("Couldn't unpack the demo from %s: %s", d->host);
        unlink(inner);
        return 1;
    }
    if (d->zip) {
        /* the inner zip out of the download, then its files */
        char inner[PATHLEN + 64];
        snprintf(inner, sizeof inner, "%s/%s", dir, d->zip);
        char *uz[] = { "unzip", "-o", "-q", arch, (char *)d->zip, "-d", dir, NULL };
        if (!run(uz, NULL, 0))
            return fail("Couldn't unpack the demo from %s: %s", d->host);
        if (d->zip2) {
            /* its second file behind the first */
            char second[PATHLEN + 64];
            snprintf(second, sizeof second, "%s/%s", dir, d->zip2);
            char *uz2[] = { "unzip", "-o", "-q", arch, (char *)d->zip2, "-d", dir, NULL };
            int ok = run(uz2, NULL, 0);
            FILE *in = ok ? fopen(second, "rb") : NULL, *out = in ? fopen(inner, "ab") : NULL;
            static char buf[1 << 16];
            size_t n;
            ok = in && out;
            while (ok && (n = fread(buf, 1, sizeof buf, in)) > 0)
                ok = fwrite(buf, 1, n, out) == n;
            if (in)
                fclose(in);
            if (out && fclose(out))
                ok = 0;
            unlink(second);
            if (!ok)
                return fail("Couldn't unpack the demo from %s: %s", d->host);
        }
        unlink(arch);
        un[a++] = "unzip";
        un[a++] = "-o";
        un[a++] = "-q";
        un[a++] = inner;
        for (int i = 0; d->files[i].name; i++)
            un[a++] = (char *)d->files[i].name;
        un[a++] = "-d";
        un[a++] = dir;
        un[a] = NULL;
        if (!run(un, NULL, 0))
            return fail("Couldn't unpack the demo from %s: %s", d->host);
        unlink(inner);
        return 1;
    }
    size_t zl = strlen(d->url);
    if ((zl > 4 && !strcmp(d->url + zl - 4, ".zip")) || (zl > 5 && !strcmp(d->url + zl - 5, ".port"))) {
        /* a zip whose files are listed (a release of a game's port: its game files out of it, at their paths
         * below `dir`). PortMaster's .port files are zips too */
        un[a++] = "unzip";
        un[a++] = "-o";
        un[a++] = "-q";
        un[a++] = arch;
        for (int i = 0; d->files[i].name; i++) {
            snprintf(names[i], sizeof names[i], "%s%s%s", d->dir, d->dir[0] ? "/" : "", d->files[i].name);
            un[a++] = names[i];
        }
        un[a++] = "-d";
        un[a++] = dir;
        un[a] = NULL;
        if (!run(un, NULL, 0))
            return fail("Couldn't unpack the game from %s: %s", d->host);
        unlink(arch);
        return 1;
    }
    un[a++] = "tar";
    /* 1 MB records: written in tar's 10 KB ones, the 7.5 MB took 9 s on an exFAT card, so 2.5 s */
    un[a++] = "-b";
    un[a++] = "2048";
    un[a++] = "-xzf";
    un[a++] = arch;
    un[a++] = "--no-same-owner";    /* the card's exFAT keeps no owner */
    un[a++] = "-C";
    un[a++] = dir;
    for (int i = 0; d->files[i].name; i++) {
        snprintf(names[i], sizeof names[i], "%s%s%s", d->dir, d->dir[0] ? "/" : "", d->files[i].name);
        un[a++] = names[i];
    }
    un[a] = NULL;
    if (!run(un, NULL, 0))
        return fail("Couldn't unpack the demo from %s: %s", d->host);
    unlink(arch);
    return 1;
}

/* the job's demo, and its second download behind it (DEMO_WITH), into the same staging directory */
static int fetch(const char *stage)
{
    const demo_src *w = demo_with(job_demo);
    return fetch_one(stage, job_demo, 0) && (!w || fetch_one(stage, w, job_demo->size));
}

/* the plan's CD image k cut into its music folder by cdrip, an encoder on each of the A9's two
 * cores; its lines ("total N", then "+N trackNN") move the gauge over the image's weight */
static int cut(int k)
{
    atomic_store(&iprog.phase, 3);
    mkdirs(job->cdmusic[k]);
    mkdir(job->cdmusic[k], 0755);
    char exe[PATHLEN];
    snprintf(exe, sizeof exe, "%s/cdrip", tools);
    char *argv[] = { exe, "-j", "2", job->cd[k], job->cdmusic[k], "0.4", NULL };
    snprintf(iprog.current, sizeof iprog.current, "%s", strrchr(job->cd[k], '/') + 1);
    int pfd[2];
    if (pipe(pfd))
        return fail("Couldn't start %s: %s", exe);
    fcntl(pfd[0], F_SETFL, O_NONBLOCK);
    posix_spawn_file_actions_t fa;
    posix_spawn_file_actions_init(&fa);
    posix_spawn_file_actions_adddup2(&fa, pfd[1], 1);
    posix_spawn_file_actions_addclose(&fa, pfd[0]);
    pid_t pid;
    int r = posix_spawn(&pid, exe, &fa, NULL, argv, NULL);
    posix_spawn_file_actions_destroy(&fa);
    close(pfd[1]);
    if (r) {
        close(pfd[0]);
        errno = r;
        return fail("Couldn't start %s: %s", exe);
    }
    atomic_store(&child, pid);
    long long base = atomic_load(&iprog.done), total = 0, done = 0;
    int status = 0;
    pid_t w;
    char buf[1024], line[256];
    size_t ll = 0;
    for (;;) {
        w = waitpid(pid, &status, WNOHANG);
        ssize_t got;
        while ((got = read(pfd[0], buf, sizeof buf)) > 0)
            for (ssize_t i = 0; i < got; i++) {
                if (buf[i] != '\n') {
                    if (ll < sizeof line - 1)
                        line[ll++] = buf[i];
                    continue;
                }
                line[ll] = 0;
                ll = 0;
                if (!strncmp(line, "total ", 6)) {
                    total = atoll(line + 6);
                } else if (line[0] == '+') {
                    char *sp = strchr(line, ' ');
                    done += atoll(line + 1);
                    if (sp)
                        snprintf(iprog.current, sizeof iprog.current, "%s.ogg", sp + 1);
                    if (total > 0)
                        atomic_store(&iprog.done, base + job->cdrip[k] * (done < total ? done : total) / total);
                }
            }
        if (w < 0 || w == pid)
            break;                      /* done, or install_abort took it */
        usleep(100 * 1000);
    }
    close(pfd[0]);
    atomic_store(&child, 0);
    if (w < 0 || !WIFEXITED(status) || WEXITSTATUS(status)) {
        errno = w < 0 ? ECANCELED : EIO;
        return fail("Couldn't rip the music from %s: %s", strrchr(job->cd[k], '/') + 1);
    }
    atomic_store(&iprog.done, base + job->cdrip[k]);
    return 1;
}

/* The plan's CD image k holds the game's files: every file of its folders (job->cdfolders[k], in
 * the image's top directory) into the game's directory, FOLDER/NAME in capitals, none over one
 * that is there. The image: 2352-byte sectors (the cue sheet's MODE1/2352: 16 bytes of sync and
 * header before a sector's 2048 of data), an ISO 9660 file system from sector 16 on; its plain
 * names (8.3, a version behind ';'). */
static int cd_sector(FILE *f, uint32_t lba, unsigned char *buf)
{
    return fseeko(f, (off_t)lba * 2352 + 16, SEEK_SET) == 0 && fread(buf, 1, 2048, f) == 2048;
}

static uint32_t le32(const unsigned char *p)
{
    return p[0] | p[1] << 8 | p[2] << 16 | (uint32_t)p[3] << 24;
}

/* the directory at lba (size bytes): calls fn for each entry but itself and its parent; 0 on a
 * read error or when fn returns 0 */
typedef int (*cd_fn)(FILE *f, const char *name, int is_dir, uint32_t lba, uint32_t size, void *arg);
static int cd_dir(FILE *f, uint32_t lba, uint32_t size, cd_fn fn, void *arg)
{
    unsigned char sec[2048];
    for (uint32_t off = 0; off < size; off += 2048) {
        if (!cd_sector(f, lba + off / 2048, sec))
            return 0;
        for (unsigned o = 0; o < 2048 && sec[o];) {
            const unsigned char *r = sec + o;
            unsigned len = r[0], nl = r[32];
            if (len < 34 || o + len > 2048 || 33 + nl > len)
                return 0;
            if (!(nl == 1 && r[33] <= 1)) {
                char name[256];
                memcpy(name, r + 33, nl);
                name[nl] = 0;
                char *semi = strchr(name, ';');
                if (semi)
                    *semi = 0;
                size_t n = strlen(name);
                if (n && name[n - 1] == '.')
                    name[n - 1] = 0;
                for (char *c = name; *c; c++)
                    *c = (char)toupper((unsigned char)*c);
                if (!fn(f, name, r[25] & 2, le32(r + 2), le32(r + 10), arg))
                    return 0;
            }
            o += len;
        }
    }
    return 1;
}

typedef struct {
    const char *dst;            /* the folder the files go into */
    long long done, total, base, weight;
    int count;                  /* 1: only add up the sizes */
} cd_take;

static int cd_file(FILE *f, const char *name, int is_dir, uint32_t lba, uint32_t size, void *arg)
{
    cd_take *t = arg;
    if (is_dir)
        return 1;
    if (t->count) {
        t->total += size;
        return 1;
    }
    char path[PATHLEN + 300], part[PATHLEN + 310];
    snprintf(path, sizeof path, "%s/%s", t->dst, name);
    snprintf(part, sizeof part, "%s.part", path);
    snprintf(iprog.current, sizeof iprog.current, "%.255s", name);
    if (access(path, F_OK)) {
        FILE *o = fopen(part, "wb");
        if (!o)
            return 0;
        unsigned char sec[2048];
        for (uint32_t at = 0; at < size; at += 2048) {
            uint32_t n = size - at < 2048 ? size - at : 2048;
            if (!cd_sector(f, lba + at / 2048, sec) || fwrite(sec, 1, n, o) != n) {
                fclose(o);
                unlink(part);
                return 0;
            }
            t->done += n;
            if (!(at & 0xFFFFF) && t->total > 0)
                atomic_store(&iprog.done, t->base + t->weight * t->done / t->total);
        }
        if (fclose(o) || rename(part, path)) {
            unlink(part);
            return 0;
        }
    } else
        t->done += size;
    return 1;
}

typedef struct {
    const char *folders, *game_dir;
    cd_take take;
} cd_top;

static int cd_folder(FILE *f, const char *name, int is_dir, uint32_t lba, uint32_t size, void *arg)
{
    cd_top *t = arg;
    if (!is_dir)
        return 1;
    size_t n = strlen(name);
    for (const char *p = t->folders; p && *p; p = strchr(p, ',') ? strchr(p, ',') + 1 : NULL)
        if (!strncasecmp(p, name, n) && (p[n] == ',' || !p[n])) {
            char dst[PATHLEN + 280];
            snprintf(dst, sizeof dst, "%s/%s", t->game_dir, name);
            if (!t->take.count) {
                char probe[PATHLEN + 290];
                snprintf(probe, sizeof probe, "%s/x", dst);
                mkdirs(probe);
            }
            t->take.dst = dst;
            return cd_dir(f, lba, size, cd_file, &t->take);
        }
    return 1;
}

static int cd_files(int k)
{
    atomic_store(&iprog.phase, 4);
    /* the image lies beside its cue sheet in the staging folder, under the name the plan gave it */
    char bin[PATHLEN];
    bin[0] = 0;
    for (int i = 0; i < job->nfiles; i++) {
        const char *d = job->files[i].dst;
        const char *ds = strrchr(d, '/'), *cs = strrchr(job->cd[k], '/');
        if (ds && cs && ds - d == cs - job->cd[k] && !strncmp(d, job->cd[k], (size_t)(ds - d)) && strcmp(d, job->cd[k]))
            snprintf(bin, sizeof bin, "%s", d);
    }
    FILE *f = *bin ? fopen(bin, "rb") : NULL;
    if (!f) {
        errno = ENOENT;
        return fail("Couldn't open the CD image %s: %s", *bin ? strrchr(bin, '/') + 1 : "");
    }
    unsigned char pvd[2048];
    int ok = cd_sector(f, 16, pvd) && pvd[0] == 1 && !memcmp(pvd + 1, "CD001", 5);
    cd_top top = { job->cdfolders[k], job->cdmusic[k], { NULL, 0, 0, atomic_load(&iprog.done), job->cdrip[k], 1 } };
    uint32_t rl = le32(pvd + 156 + 2), rs = le32(pvd + 156 + 10);
    ok = ok && cd_dir(f, rl, rs, cd_folder, &top) && top.take.total > 0;
    top.take.count = 0;
    ok = ok && cd_dir(f, rl, rs, cd_folder, &top);
    fclose(f);
    if (!ok) {
        errno = EIO;
        return fail("Couldn't extract the game's files from %s: %s", strrchr(bin, '/') + 1);
    }
    atomic_store(&iprog.done, top.take.base + job->cdrip[k]);
    return 1;
}

/* a whole folder's download (demo_src.tree), unpacked: its files into the job's plan, each to its
 * place below the game's folder, none over one that is there */
static size_t tree_root;
static int tree_source = -1;
static int tree_file(const char *path, const struct stat *sb, int type, struct FTW *ftw)
{
    (void)ftw;
    if (type != FTW_F)
        return 0;
    char dst[PATHLEN + 256];
    snprintf(dst, sizeof dst, "%s/%s", job_gdir, path + tree_root + 1);
    if (access(dst, F_OK) == 0)
        return 0;
    for (int i = 0; i < job->nfiles; i++)
        if (!strcmp(job->files[i].dst, dst))
            return 0;
    job->files = realloc(job->files, (size_t)(job->nfiles + 1) * sizeof *job->files);
    inst_file *o = &job->files[job->nfiles++];
    snprintf(o->src, sizeof o->src, "%s", path);
    snprintf(o->dst, sizeof o->dst, "%s", dst);
    o->size = sb->st_size;
    o->inst = tree_source;
    o->keep = o->repair = 0;
    return 0;
}

static void tree_list(const char *stage)
{
    char top[PATHLEN + 64];
    snprintf(top, sizeof top, "%s/demo/%s", stage, job_demo->dir);
    tree_root = strlen(top);
    nftw(top, tree_file, 16, FTW_PHYS);
}

static int ps1_error(const char *message)
{
    snprintf(iprog.error, sizeof iprog.error, "%s", message);
    atomic_store(&iprog.state, 3);
    return 0;
}

static void report_tr1psx(const char *name)
{
    snprintf(iprog.current, sizeof iprog.current, "%s", name);
}

static int stage_tr1psx(const char *stage, tr1psx_files *files)
{
    if (job->ps1_multiple)
        return ps1_error("Leave just one verified Tomb Raider PlayStation disc image in the install folder or on the USB drive");
    char path[PATHLEN], cue[PATHLEN], out[PATHLEN], tool[PATHLEN];
    int chd = !strcasecmp(strrchr(job->ps1_image, '.'), ".chd");
    atomic_store(&iprog.phase, 5);
    report_tr1psx(chd ? "Decompressing the CHD" : "Reading the CUE/BIN image");
    if (chd) {
        if (!chdman_path(tool, sizeof tool))
            return ps1_error("CHD import needs chdman for MiSTer (Collection tools or Disc Tools)");
        snprintf(cue, sizeof cue, "%s/ps1-disc/disc.cue", stage);
        snprintf(path, sizeof path, "%s/ps1-disc/disc.bin", stage);
        mkdirs(cue);
        char *argv[] = { tool, "extractcd", "-i", job->ps1_image, "-o", cue, "-ob", path, NULL };
        if (!run(argv, NULL, 0))
            return ps1_error("Couldn't unpack the Tomb Raider CHD");
    } else
        snprintf(cue, sizeof cue, "%s", job->ps1_image);
    snprintf(out, sizeof out, "%s/ps1-media", stage);
    static const char *dirs[] = { "FMV", "DELDATA", "audio/1" };
    for (size_t i = 0; i < sizeof dirs / sizeof dirs[0]; i++) {
        snprintf(path, sizeof path, "%s/%s/file", out, dirs[i]);
        mkdirs(path);
    }
    const char *error = tr1psx_extract(cue, out, files, report_tr1psx);
    if (error)
        return ps1_error(error);
    snprintf(job_gdir, sizeof job_gdir, "%s", job->openlara_dest);
    tree_root = strlen(out);
    tree_source = -2; /* PlayStation preparation has its own indicator. */
    int result = nftw(out, tree_file, 16, FTW_PHYS);
    tree_source = -1;
    if (result)
        return ps1_error("Couldn't stage the extracted Tomb Raider media");
    if (chd)
        files->count = 0; /* the generated CUE and BIN go with the scratch directory */
    return 1;
}

static void spent_tr1psx(const tr1psx_files *files)
{
    const char *slash = strrchr(job->ps1_image, '/');
    for (int i = 0; slash && i < files->count; i++) {
        char path[PATHLEN];
        int n = snprintf(path, sizeof path, "%.*s/%s", (int)(slash - job->ps1_image),
                         job->ps1_image, files->name[i]);
        if (n > 0 && (size_t)n < sizeof path)
            unlink(path);
    }
    unlink(job->ps1_image);
}

/* Match the delete dialog: count regular game files, including any saves already present. */
static int installed_count(const char *path, const struct stat *st, int type, struct FTW *walk)
{
    (void)path;
    (void)walk;
    if (type == FTW_DNR || type == FTW_NS)
        return 1;
    if (type == FTW_F) {
        iprog.installed_files++;
        iprog.installed_bytes += st->st_size;
    }
    return 0;
}

static void *worker(void *arg)
{
    (void)arg;
    double m0 = mono();
    char inst[PATHLEN], stage[PATHLEN];
    snprintf(inst, sizeof inst, "%s/install", job_root);
    snprintf(stage, sizeof stage, "%s/.unpack", inst);
    nftw(stage, rm_tree, 16, FTW_DEPTH | FTW_PHYS);
    tr1psx_files ps1_files;
    if (*job->ps1_image) {
        if (!stage_tr1psx(stage, &ps1_files))
            goto out;
        atomic_store(&iprog.ps1_ms, (int)((mono() - m0) * 1000));
    }
    if (job_demo && !fetch(stage))
        goto out;
    if (job_demo && job_demo->tree)
        tree_list(stage);
    if (job->ninst) {
        atomic_store(&iprog.phase, 0);
        for (int k = 0; k < job->ninst; k++) {
            char sk[PATHLEN];
            snprintf(sk, sizeof sk, "%s/%d", stage, k);
            mkdirs(sk);
            mkdir(sk, 0755);
            if (!unpack(k, sk))
                goto out;
        }
    }
    atomic_store(&iprog.phase, 1);
    for (int i = 0; i < job->nfiles; i++) {
        inst_file *f = &job->files[i];
        const char *b = strrchr(f->dst, '/');
        snprintf(iprog.current, sizeof iprog.current, "%.255s", b ? b + 1 : f->dst);
        char src[PATHLEN];
        if (f->inst >= 0) {
            char sk[PATHLEN];
            snprintf(sk, sizeof sk, "%s/%d", stage, f->inst);
            if (!resolve_ci(sk, f->src, src, sizeof src)) {
                errno = ENOENT;
                fail("%s wasn't in the setup file (%s)", iprog.current);
                goto out;
            }
        } else {
            snprintf(src, sizeof src, "%s", f->src);
        }
        mkdirs(f->dst);
        if (f->repair) {
            if (!copy(src, f->dst, f->inst == -1, f->size)) {
                fail("Couldn't repair %s: %s", iprog.current);
                goto out;
            }
            if (!f->keep)
                unlink(src);
        } else if (f->keep && f->inst == -1) {
            /* a file other games take too (the NAOMI's BIOS set), or a USB drive's: copied, the source stays */
            if (!copy(src, f->dst, 1, 0)) {
                fail("Couldn't copy %s: %s", iprog.current);
                goto out;
            }
        } else if (rename(src, f->dst) == 0) {
            if (f->inst == -1)
                atomic_fetch_add(&iprog.done, f->size);
        } else if (errno == EXDEV) {
            /* another file system (the game's data folder on a USB drive): copied, a file of the
             * install folder left where it is, one unpacked from a setup file removed */
            if (!copy(src, f->dst, f->inst == -1, 0)) {
                fail("Couldn't copy %s: %s", iprog.current);
                goto out;
            }
            if (f->inst >= 0)
                unlink(src);
        } else {
            fail("Couldn't move %s: %s", iprog.current);
            goto out;
        }
        atomic_store(&iprog.file, i + 1);
    }
    for (int k = 0; k < job->ncd; k++)
        if (!(job->cdfolders[k] ? cd_files(k) : cut(k)))
            goto out;
    if (*job->openlara_dest) {
        iprog.installed_files = 0;
        if (nftw(job->openlara_dest, installed_count, 16, FTW_PHYS | FTW_MOUNT))
            iprog.installed_files = -1;
    }
    if (*job->ps1_image && !install_on_usb(job->ps1_image))
        spent_tr1psx(&ps1_files);
    /* the setup files and their parts are spent */
    for (int k = 0; k < job->ninst; k++) {
        if (install_on_usb(job->inst[k]))
            continue;                   /* (a USB drive's stays) */
        unlink(job->inst[k]);
        if (setups_arch(job->inst[k]))
            continue;                   /* (a 7-Zip archive: no parts) */
        char base[PATHLEN], pat[1200];
        snprintf(base, sizeof base, "%s", job->inst[k]);
        char *dot = strrchr(base, '.');
        if (dot)
            *dot = 0;
        char *slash = strrchr(base, '/');
        *slash = 0;
        snprintf(pat, sizeof pat, "%s-*.bin", slash + 1);
        DIR *d = opendir(base);
        struct dirent *e;
        while (d && (e = readdir(d)))
            if (!fnmatch(pat, e->d_name, 0)) {
                char p[PATHLEN];
                snprintf(p, sizeof p, "%s/%s", base, e->d_name);
                unlink(p);
            }
        if (d)
            closedir(d);
    }
    atomic_store(&iprog.state, 2);
out:
    nftw(stage, rm_tree, 16, FTW_DEPTH | FTW_PHYS);
    nftw(inst, rm_empty, 16, FTW_DEPTH | FTW_PHYS);
    sync();
    iprog.t1 = iprog.t0 + (mono() - m0);
    return NULL;
}

/* the file system PATH will be on (its nearest directory that is there): 1 with it */
static int fs_of(const char *path, struct stat *st, struct statvfs *vf)
{
    char p[PATHLEN];
    snprintf(p, sizeof p, "%s", path);
    for (char *e; (e = strrchr(p, '/')) && e != p;) {
        *e = 0;
        if (!stat(p, st))
            return !statvfs(p, vf);
    }
    return 0;
}

/* Room for the files copied from a USB drive (a moved file needs none): on the drive of the game's data folder, and
 * on the card for a CD image that is staged there. 0 with the text when it is short */
static int copies_fit(const inst_plan *p, const char *inst)
{
    long long need[2] = { 0, 0 };       /* the staging folder's, the data folder's */
    const char *at[2] = { NULL, NULL };
    size_t n = strlen(inst);
    for (int i = 0; i < p->nfiles; i++) {
        const inst_file *f = &p->files[i];
        if (f->inst != -1 || !install_on_usb(f->src))
            continue;
        int b = strncmp(f->dst, inst, n) || f->dst[n] != '/';
        need[b] += f->size, at[b] = f->dst;
    }
    struct stat st[2];
    struct statvfs vf[2];
    for (int b = 0; b < 2; b++)
        if (at[b] && !fs_of(at[b], &st[b], &vf[b]))
            at[b] = NULL;
    if (at[0] && at[1] && st[0].st_dev == st[1].st_dev)
        need[1] += need[0];
    for (int b = 1; b >= 0; b--) {
        long long room = at[b] ? (long long)vf[b].f_bavail * (long long)vf[b].f_frsize : 0;
        if (at[b] && room < need[b] + (32ll << 20)) {
            snprintf(iprog.error, sizeof iprog.error, "Not enough space: %.0f MB needed to copy the files from the USB "
                     "drive, %.0f MB free", (need[b] + (32ll << 20)) / 1e6, room / 1e6);
            return 0;
        }
    }
    return 1;
}

static void start(inst_plan *p, const char *root, double now, const demo_src *demo)
{
    job = p;
    job_demo = demo;
    snprintf(job_root, sizeof job_root, "%s", root);
    atomic_store(&iprog.done, 0);
    atomic_store(&iprog.file, 0);
    atomic_store(&iprog.ps1_ms, 0);
    iprog.installed_bytes = 0;
    iprog.installed_files = -1;
    atomic_store(&iprog.phase, demo ? 2 : p->ninst ? 0 : 1);
    iprog.error[0] = iprog.current[0] = 0;
    iprog.t0 = now, iprog.t1 = now;
    /* room for the unpacked files beside the setup files */
    struct statvfs vf;
    char inst[PATHLEN];
    snprintf(inst, sizeof inst, "%s/install", root);
    if (p->unpack && statvfs(inst, &vf) == 0 && (long long)vf.f_bavail * (long long)vf.f_frsize < p->unpack + (32ll << 20)) {
        snprintf(iprog.error, sizeof iprog.error, "Not enough space on the card: %.0f MB needed to unpack, %.0f MB "
            "free",
                 (p->unpack + (32ll << 20)) / 1e6, (double)vf.f_bavail * vf.f_frsize / 1e6);
        atomic_store(&iprog.state, 3);
        return;
    }
    if (p->usb && !copies_fit(p, inst)) {
        atomic_store(&iprog.state, 3);
        return;
    }
    atomic_store(&iprog.state, 1);
    pthread_t th;
    if (pthread_create(&th, NULL, worker, NULL) != 0) {
        snprintf(iprog.error, sizeof iprog.error, "Couldn't start the install");
        atomic_store(&iprog.state, 3);
        return;
    }
    pthread_detach(th);
}

void install_start(inst_plan *p, const char *root, double now)
{
    start(p, root, now, NULL);
}

void install_demo_start(inst_plan *p, const char *root, const char *game_id, const char *dir, double now)
{
    const demo_src *d = find_demo(game_id);
    install_free(p);
    game_path(job_gdir, sizeof job_gdir, root, dir);
    if (d && d->tree) {
        /* a whole folder: its files are listed once it is unpacked (tree_list); the files downloaded
         * beside it count twice too, as downloaded and as moved */
        p->complete = 1;
        p->total = d->size + d->tree;
        for (int i = 0; d->extra[i].url; i++)
            p->total += d->extra[i].size;
        start(p, root, now, d);
        return;
    }
    const demo_src *w = demo_with(d);
    for (const demo_src *s = d; s; s = s == d ? w : NULL)   /* the entry's files, then its second download's */
        for (int i = 0; s->files[i].name; i++) {
            char dst[PATHLEN];
            char gd[PATHLEN];
            game_path(gd, sizeof gd, root, dir);
            snprintf(dst, sizeof dst, "%s/%s", gd, s->files[i].as ? s->files[i].as : s->files[i].name);
            if (access(dst, F_OK) == 0)
                continue;               /* never over a file that is there */
            p->files = realloc(p->files, (size_t)(p->nfiles + 1) * sizeof *p->files);
            inst_file *o = &p->files[p->nfiles++];
            snprintf(o->src, sizeof o->src, "%s/install/.unpack/demo/%s%s%s", root, s->dir, s->dir[0] ? "/" : "",
                     s->files[i].name);
            snprintf(o->dst, sizeof o->dst, "%s", dst);
            o->size = s->files[i].size;
            o->inst = -1;
            o->keep = o->repair = 0;
            p->total += o->size;
        }
    p->complete = 1;
    if (!p->nfiles)
        d = NULL;                   /* its files are there: nothing to fetch */
    if (d)
        p->total += d->size + (w ? w->size : 0);    /* the downloads first, then the files */
    start(p, root, now, d);
}
