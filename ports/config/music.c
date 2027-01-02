/* music.c - Pinedra Collection's music player (music.h): where each game keeps its music, the
 * tracks' names, Doom's MUS as MIDI, and the playing through the runtime's SDL2_mixer, which is
 * opened with dlopen at the first track (a card without it, or a build on a PC without it, runs
 * Collection as before, the player saying so). */
#ifndef _GNU_SOURCE
#define _GNU_SOURCE
#endif
#include <ctype.h>
#include <dirent.h>
#include <math.h>
#include <dlfcn.h>
#include <fcntl.h>
#include <pthread.h>
#include <signal.h>
#include <spawn.h>
#include <stdatomic.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <sys/stat.h>
#include <sys/wait.h>
#include <unistd.h>

#include <SDL2/SDL.h>

#include "gdrom.h"
#include "music.h"

/* the OPL player of Heretic's and Hexen's engine (ports/hexen/oplmus.c), "" none: music_set_opl */
static char opl_exe[600];

void music_set_opl(const char *exe) { snprintf(opl_exe, sizeof opl_exe, "%s", exe ? exe : ""); }

/* Tyrian's music player (ports/tyrian/tyrian-music.c), "" none: music_set_tyrian */
static char tyr_exe[600];

void music_set_tyrian(const char *exe) { snprintf(tyr_exe, sizeof tyr_exe, "%s", exe ? exe : ""); }
/* Homeworld's (ports/homeworld/homeworld-music.c), "" none: music_set_homeworld */
static char hw_exe[600];
void music_set_homeworld(const char *exe) { snprintf(hw_exe, sizeof hw_exe, "%s", exe ? exe : ""); }
/* the folder the games' programs lie in, "" none: music_set_programs. A place written "@FOLDER/..." is looked
 * for there */
static char prog_dir[600];
void music_set_programs(const char *dir) { snprintf(prog_dir, sizeof prog_dir, "%s", dir ? dir : ""); }

/* stb_image's inflate (art.c holds stb_image), for a zip's deflated entries */
extern int stbi_zlib_decode_noheader_buffer(char *obuffer, int olen, const char *ibuffer, int ilen);

static unsigned rd16(const uint8_t *p) { return p[0] | p[1] << 8; }
static unsigned rd32(const uint8_t *p) { return p[0] | p[1] << 8 | p[2] << 16 | (unsigned)p[3] << 24; }
static unsigned be16(const uint8_t *p) { return (unsigned)p[0] << 8 | p[1]; }
static unsigned be32(const uint8_t *p) { return (unsigned)p[0] << 24 | (unsigned)p[1] << 16 | (unsigned)p[2] << 8 | p[3]; }
#include "dfgob.h"
#include "organya.h"
#include "godotpck.h"

static uint8_t *read_at(FILE *f, unsigned long off, size_t n)
{
    uint8_t *d = malloc(n ? n : 1);
    if (d && (fseek(f, (long)off, SEEK_SET) != 0 || fread(d, 1, n, f) != n)) {
        free(d);
        d = NULL;
    }
    return d;
}

/* DIR/REL with each part of REL found in either case (exFAT does not care, a drive's ext4 does) */
static int ci_path(const char *dir, const char *rel, char *out, size_t n)
{
    snprintf(out, n, "%s", dir);
    char buf[512];
    snprintf(buf, sizeof buf, "%s", rel);
    char *save = NULL;
    for (char *c = strtok_r(buf, "/", &save); c; c = strtok_r(NULL, "/", &save)) {
        size_t l = strlen(out);
        snprintf(out + l, n - l, "/%s", c);
        if (access(out, F_OK) == 0)
            continue;
        out[l] = 0;
        DIR *d = opendir(out);
        if (!d)
            return 0;
        struct dirent *e;
        int found = 0;
        while ((e = readdir(d)))
            if (!strcasecmp(e->d_name, c)) {
                snprintf(out + l, n - l, "/%s", e->d_name);
                found = 1;
                break;
            }
        closedir(d);
        if (!found)
            return 0;
    }
    return access(out, F_OK) == 0;
}

/* names in the order a person counts: track2 before track10 */
static int natcmp(const char *a, const char *b)
{
    while (*a && *b) {
        if (isdigit((unsigned char)*a) && isdigit((unsigned char)*b)) {
            while (*a == '0' && isdigit((unsigned char)a[1]))
                a++;
            while (*b == '0' && isdigit((unsigned char)b[1]))
                b++;
            size_t la = strspn(a, "0123456789"), lb = strspn(b, "0123456789");
            if (la != lb)
                return la < lb ? -1 : 1;
            int c = strncmp(a, b, la);
            if (c)
                return c;
            a += la, b += lb;
            continue;
        }
        int ca = tolower((unsigned char)*a), cb = tolower((unsigned char)*b);
        if (ca != cb)
            return ca < cb ? -1 : 1;
        a++, b++;
    }
    return *a ? 1 : *b ? -1 : 0;
}

/* a name in capitals as a title: WINNOWING HALL -> Winnowing Hall, GUARDIAN OF ICE -> Guardian of
 * Ice; one with small letters stays */
static void title_case(const char *s, char *out, size_t n)
{
    static const char *SMALL[] = { "of", "the", "a", "an", "and", "in", "on", "to", "at", "for" };
    int lower = 0;
    for (const char *p = s; *p; p++)
        lower |= islower((unsigned char)*p);
    size_t o = 0;
    for (const char *p = s; *p && o + 1 < n; p++) {
        int start = p == s || p[-1] == ' ' || p[-1] == '-';
        char c = *p;
        if (!lower) {
            c = (char)tolower((unsigned char)c);
            if (start) {
                size_t wl = strcspn(p, " -");
                int small = 0;
                for (size_t k = 0; p != s && k < sizeof SMALL / sizeof SMALL[0]; k++)
                    small |= wl == strlen(SMALL[k]) && !strncasecmp(p, SMALL[k], wl);
                if (!small)
                    c = (char)toupper((unsigned char)c);
            }
        }
        out[o++] = c;
    }
    out[o] = 0;
}

/* a file's label: track02, Track_02, 02 and 002 are "Track 2"; else its name without the ending,
 * underscores as spaces */
static void file_label(const char *name, char *out, size_t n)
{
    char b[256];
    snprintf(b, sizeof b, "%s", name);
    char *dot = strrchr(b, '.');
    if (dot && dot != b)
        *dot = 0;
    const char *p = b;
    if (!strncasecmp(p, "track", 5)) {
        p += 5;
        while (*p == '_' || *p == ' ' || *p == '-')
            p++;
    }
    size_t dl = strspn(p, "0123456789");
    if (dl && dl <= 3 && !p[dl]) {
        snprintf(out, n, "Track %d", atoi(p));
        return;
    }
    for (char *q = b; *q; q++)
        if (*q == '_')
            *q = ' ';
    snprintf(out, n, "%s", b);
}

/* the kinds a track's file can be: 1 audio (Ogg Vorbis, MP3, WAV), 2 MIDI, 0 none */
static int track_kind(const char *name)
{
    const char *e = strrchr(name, '.');
    if (!e)
        return 0;
    if (!strcasecmp(e, ".ogg") || !strcasecmp(e, ".mp3") || !strcasecmp(e, ".wav"))
        return 1;
    if (!strcasecmp(e, ".mid") || !strcasecmp(e, ".midi"))
        return 2;
    return 0;
}

/* a file's MF_* by its name, as track_kind takes it */
static unsigned char file_format(const char *name)
{
    const char *e = strrchr(name, '.');
    return !e ? MF_NONE : !strcasecmp(e, ".ogg") ? MF_OGG : !strcasecmp(e, ".mp3") ? MF_MP3
         : !strcasecmp(e, ".wav") ? MF_WAV : track_kind(name) == 2 ? MF_MIDI : MF_NONE;
}

int music_format(const mtrack *t)
{
    return t->aica == 2 ? MF_ADX : t->aica ? MF_AICA : t->org ? MF_ORG : t->tyr == 2 ? MF_WXD
         : t->opl || t->tyr ? MF_OPL : t->adx ? MF_ADX : t->midi ? MF_MIDI : t->fmt;
}

const char *music_format_name(int f)
{
    static const char *const N[MF_N] = { "", "OGG", "MP3", "WAV", "MIDI", "ADX", "OPL", "AICA", "ORG", "WXD" };
    return f > 0 && f < MF_N ? N[f] : "";
}

#define MIN_AUDIO 32768                 /* shorter audio files are a game's stings, not music */

/* ---- the tracks while a game's are gathered ----------------------------------------------- */

typedef struct {
    mtrack t;
    char key[200];                      /* what they are sorted by (a zip's: the entry's name) */
    char nm[80];                        /* its own name, which the titles' table knows it by (NAMES): a file's
                                         * or an entry's without its ending, a lump's, a music program's */
    int seq;
} item;
typedef struct {
    item *v;
    int n, cap;
} ilist;

static item *push(ilist *L)
{
    if (L->n == L->cap) {
        int cap = L->cap ? L->cap * 2 : 64;
        item *v = realloc(L->v, (size_t)cap * sizeof *v);
        if (!v)
            return NULL;
        L->v = v, L->cap = cap;
    }
    item *it = &L->v[L->n];
    memset(it, 0, sizeof *it);
    it->seq = L->n++;
    return it;
}

static int by_key(const void *a, const void *b)
{
    const item *x = a, *y = b;
    int c = natcmp(x->key, y->key);
    return c ? c : x->seq - y->seq;
}

/* a file's name without its folders and its ending, as a track's own name */
static void own_name(const char *file, char *out, size_t n)
{
    const char *b = strrchr(file, '/');
    snprintf(out, n, "%s", b ? b + 1 : file);
    char *dot = strrchr(out, '.');
    if (dot && dot != out)
        *dot = 0;
}

/* One music cue per mission. The level's SNI mixes WAVs, sound effects and sprites.
 * Its directory starts at 0x14 and the entries count their offsets from byte 4. */
static void scan_mdk(const char *dir, ilist *L)
{
    static const char *cue[] = { "H1", "SONG_ACTIVE", "MISSB3", "MISSION", "MUSIC3", "TREK" };
    for (int i = 0; i < 6; i++) {
        char rel[64], path[600];
        snprintf(rel, sizeof rel, "LEVEL%d/LEVEL%dO.SNI", i + 3, i + 3);
        if (!ci_path(dir, rel, path, sizeof path))
            continue;
        FILE *f = fopen(path, "rb");
        if (!f)
            continue;
        struct stat st;
        uint8_t h[24];
        if (!fstat(fileno(f), &st) && fread(h, 1, sizeof h, f) == sizeof h && rd32(h + 20) <= 65536) {
            unsigned count = rd32(h + 20);
            for (unsigned j = 0; j < count && fread(h, 1, sizeof h, f) == sizeof h; j++) {
                if (strncmp((char *)h, cue[i], 12))
                    continue;
                unsigned off = rd32(h + 16), len = rd32(h + 20);
                if (off > 0x7ffffffb || len < 44 || len > 8 * 1024 * 1024 ||
                    (long long)off + 4 + len > st.st_size ||
                    fseek(f, off + 4, SEEK_SET) || fread(h, 1, 12, f) != 12 ||
                    memcmp(h, "RIFF", 4) || memcmp(h + 8, "WAVE", 4))
                    break;
                item *it = push(L);
                if (!it)
                    break;
                snprintf(it->t.path, sizeof it->t.path, "%s", path);
                snprintf(it->t.label, sizeof it->t.label, "Mission %d", i + 1);
                snprintf(it->nm, sizeof it->nm, "mission%d", i + 1);
                it->t.kind = MT_RANGE;
                it->t.fmt = MF_WAV;
                it->t.off = off + 4;
                it->t.len = len;
                break;
            }
        }
        fclose(f);
    }
}

/* a folder of files: sorted by name */
static void scan_dir(const char *path, int midi_ok, ilist *L)
{
    DIR *d = opendir(path);
    if (!d)
        return;
    int first = L->n;
    struct dirent *e;
    while ((e = readdir(d))) {
        int k = track_kind(e->d_name);
        if (e->d_name[0] == '.' || !k || (k == 2 && !midi_ok))
            continue;
        char p[1024];
        struct stat sb;
        snprintf(p, sizeof p, "%s/%s", path, e->d_name);
        if (stat(p, &sb) != 0 || !S_ISREG(sb.st_mode) || (k == 1 && sb.st_size < MIN_AUDIO))
            continue;
        item *it = push(L);
        if (!it)
            break;
        snprintf(it->t.path, sizeof it->t.path, "%s", p);
        snprintf(it->key, sizeof it->key, "%s", e->d_name);
        own_name(e->d_name, it->nm, sizeof it->nm);
        file_label(e->d_name, it->t.label, sizeof it->t.label);
        it->t.kind = MT_FILE;
        it->t.midi = k == 2;
        it->t.fmt = file_format(e->d_name);
    }
    closedir(d);
    qsort(L->v + first, (size_t)(L->n - first), sizeof *L->v, by_key);
}

/* a dynamic soundtrack changes with the fight: the short pieces between its parts (_atr00,
 * _etr01) are left out */
static int transition(const char *name)
{
    for (const char *p = name; (p = strchr(p, '_')); p++)
        if ((p[1] == 'a' || p[1] == 'e' || p[1] == 'A' || p[1] == 'E') && (p[2] == 't' || p[2] == 'T') &&
            (p[3] == 'r' || p[3] == 'R') && isdigit((unsigned char)p[4]))
            return 1;
    return 0;
}

/* the music/ folder of one zip archive (a .pk3, a .gro) */
static void scan_zip(const char *path, int midi_ok, ilist *L)
{
    FILE *f = fopen(path, "rb");
    if (!f)
        return;
    uint8_t *cd = NULL;
    if (fseek(f, 0, SEEK_END) != 0)
        goto out;
    long size = ftell(f), tail = size < 65557 ? size : 65557;
    uint8_t *t = size > 22 ? read_at(f, (unsigned long)(size - tail), (size_t)tail) : NULL;
    if (!t)
        goto out;
    long e = -1;
    for (long i = tail - 22; i >= 0; i--)
        if (!memcmp(t + i, "PK\5\6", 4)) {
            e = i;
            break;
        }
    unsigned cdlen = e >= 0 ? rd32(t + e + 12) : 0, cdoff = e >= 0 ? rd32(t + e + 16) : 0;
    free(t);
    if (e < 0 || cdlen > (32u << 20) || !(cd = read_at(f, cdoff, cdlen)))
        goto out;
    for (unsigned i = 0; i + 46 <= cdlen && !memcmp(cd + i, "PK\1\2", 4);) {
        unsigned meth = rd16(cd + i + 10), csz = rd32(cd + i + 20), usz = rd32(cd + i + 24);
        unsigned nl = rd16(cd + i + 28), xl = rd16(cd + i + 30), cl = rd16(cd + i + 32), lho = rd32(cd + i + 42);
        if (i + 46 + nl > cdlen)
            break;
        char name[200];
        snprintf(name, sizeof name, "%.*s", (int)(nl < sizeof name ? nl : sizeof name - 1), (const char *)cd + i + 46);
        i += 46 + nl + xl + cl;
        int k = track_kind(name);
        if (strncasecmp(name, "music/", 6) || !k || (k == 2 && !midi_ok) || (meth != 0 && meth != 8) ||
            (k == 1 && usz < MIN_AUDIO) || usz > (96u << 20) || transition(name))
            continue;
        item *it = push(L);
        if (!it)
            break;
        snprintf(it->t.path, sizeof it->t.path, "%s", path);
        snprintf(it->key, sizeof it->key, "%s", name + 6);
        own_name(name + 6, it->nm, sizeof it->nm);
        /* a subfolder's name before the file's: AmonComplex - Medium */
        char rel[200], lab[80];
        snprintf(rel, sizeof rel, "%s", name + 6);
        char *slash = strrchr(rel, '/');
        file_label(slash ? slash + 1 : rel, lab, sizeof lab);
        if (slash) {
            *slash = 0;
            for (char *q = rel; *q; q++)
                if (*q == '_' || *q == '/')
                    *q = ' ';
            snprintf(it->t.label, sizeof it->t.label, "%.38s - %.38s", rel, lab);
        } else
            snprintf(it->t.label, sizeof it->t.label, "%s", lab);
        it->t.kind = MT_ZIP;
        it->t.off = lho, it->t.len = csz, it->t.ulen = usz, it->t.method = (unsigned char)meth;
        it->t.midi = k == 2;
        it->t.fmt = file_format(name);
    }
out:
    free(cd);
    fclose(f);
}

static int by_name(const void *a, const void *b) { return natcmp(*(char *const *)a, *(char *const *)b); }

/* a folder's archives, in their names' order (pak0 to pak8: a later one's entry of the same name
 * is the one the game plays), their music/ entries sorted, each name once */
static void scan_zips(const char *path, int midi_ok, ilist *L)
{
    DIR *d = opendir(path);
    if (!d)
        return;
    char *names[256];
    int nn = 0;
    struct dirent *e;
    while ((e = readdir(d)) && nn < 256) {
        const char *x = strrchr(e->d_name, '.');
        if (e->d_name[0] != '.' && x && (!strcasecmp(x, ".pk3") || !strcasecmp(x, ".gro")))
            names[nn++] = strdup(e->d_name);
    }
    closedir(d);
    qsort(names, (size_t)nn, sizeof *names, by_name);
    int first = L->n;
    for (int i = 0; i < nn; i++) {
        char p[1024];
        snprintf(p, sizeof p, "%s/%s", path, names[i]);
        scan_zip(p, midi_ok, L);
        free(names[i]);
    }
    qsort(L->v + first, (size_t)(L->n - first), sizeof *L->v, by_key);
    int o = first;
    for (int i = first; i < L->n; i++)
        if (i + 1 >= L->n || strcasecmp(L->v[i].key, L->v[i + 1].key))
            L->v[o++] = L->v[i];
    L->n = o;
}

/* ---- the Doom engine's WADs ------------------------------------------------------------------ */

typedef struct {
    FILE *f;
    unsigned n;
    uint8_t *dir;                       /* 16 bytes a lump: place, size, name (8) */
} wad;

static int wad_open(wad *w, const char *path)
{
    memset(w, 0, sizeof *w);
    uint8_t h[12];
    if (!(w->f = fopen(path, "rb")) || fread(h, 1, 12, w->f) != 12 || (memcmp(h, "IWAD", 4) && memcmp(h, "PWAD", 4)) ||
        rd32(h + 4) > 65536 || !(w->dir = read_at(w->f, rd32(h + 8), rd32(h + 4) * 16u))) {
        if (w->f)
            fclose(w->f);
        w->f = NULL;
        return 0;
    }
    w->n = rd32(h + 4);
    return 1;
}

static void wad_close(wad *w)
{
    if (w->f)
        fclose(w->f);
    free(w->dir);
    w->f = NULL, w->dir = NULL;
}

static void lump_name(const wad *w, unsigned i, char *out)
{
    snprintf(out, 9, "%.8s", (const char *)w->dir + 16 * i + 8);
}

static int lump_find(const wad *w, const char *name)
{
    char nm[9];
    for (int i = (int)w->n - 1; i >= 0; i--) {      /* the last of a name counts */
        lump_name(w, (unsigned)i, nm);
        if (!strcasecmp(nm, name))
            return i;
    }
    return -1;
}

/* the lump's bytes as music: MUS or MIDI */
static int lump_music(const wad *w, unsigned i)
{
    unsigned off = rd32(w->dir + 16 * i), len = rd32(w->dir + 16 * i + 4);
    uint8_t m[4];
    return len >= 16 && len < (1u << 20) && fseek(w->f, off, SEEK_SET) == 0 && fread(m, 1, 4, w->f) == 4 &&
           (!memcmp(m, "MUS\x1a", 4) || !memcmp(m, "MThd", 4));
}

static item *push_lump(ilist *L, const char *path, const wad *w, unsigned i, const char *label)
{
    item *it = push(L);
    if (!it)
        return NULL;
    snprintf(it->t.path, sizeof it->t.path, "%s", path);
    snprintf(it->t.label, sizeof it->t.label, "%s", label);
    lump_name(w, i, it->key);
    lump_name(w, i, it->nm);
    it->t.kind = MT_RANGE;
    it->t.off = rd32(w->dir + 16 * i), it->t.len = rd32(w->dir + 16 * i + 4);
    it->t.midi = 1;
    return it;
}

/* Doom II's and Final Doom's maps' music, MAP01 to MAP32 (the lumps' names are the tunes') */
static const char *D2MAP[32] = {
    "RUNNIN", "STALKS", "COUNTD", "BETWEE", "DOOM", "THE_DA", "SHAWN", "DDTBLU", "IN_CIT", "DEAD", "STLKS2",
    "THEDA2", "DOOM2", "DDTBL2", "RUNNI2", "DEAD2", "STLKS3", "ROMERO", "SHAWN2", "MESSAG", "COUNT2", "DDTBL3",
    "AMPIE", "THEDA3", "ADRIAN", "MESSG2", "ROMER2", "TENSE", "SHAWN3", "OPENIN", "EVIL", "ULTIMA",
};

static void doom_label(const char *name, int heretic, char *out, size_t n)
{
    static const struct { const char *lump, *label; } SPECIAL[] = {
        { "INTER", "Intermission" }, { "INTRO", "Title" }, { "INTROA", "Title (another)" }, { "VICTOR", "Victory" },
        { "BUNNY", "Bunny" }, { "DM2TTL", "Title" }, { "DM2INT", "Intermission" }, { "READ_M", "Story text" },
        { "TITL", "Title" }, { "INTR", "Intermission" }, { "CPTD", "Finale" },
    };
    const char *s = name + (heretic ? 4 : 2);
    if ((s[0] == 'E' || s[0] == 'e') && isdigit((unsigned char)s[1]) && (s[2] == 'M' || s[2] == 'm') &&
        isdigit((unsigned char)s[3]) && !s[4]) {
        snprintf(out, n, "E%cM%c", s[1], s[3]);
        return;
    }
    for (int i = 0; !heretic && i < 32; i++)
        if (!strcasecmp(s, D2MAP[i])) {
            snprintf(out, n, "MAP%02d", i + 1);
            return;
        }
    for (size_t i = 0; i < sizeof SPECIAL / sizeof SPECIAL[0]; i++)
        if (!strcasecmp(s, SPECIAL[i].lump)) {
            snprintf(out, n, "%s", SPECIAL[i].label);
            return;
        }
    snprintf(out, n, "%s", s);
}

/* Doom's games (lumps D_...) and Heretic (MUS_...): in the WAD's order */
static void scan_wad(const char *path, int heretic, ilist *L)
{
    wad w;
    if (!wad_open(&w, path))
        return;
    const char *pre = heretic ? "MUS_" : "D_";
    for (unsigned i = 0; i < w.n; i++) {
        char nm[9], lab[80];
        lump_name(&w, i, nm);
        /* (a WAD that holds a piece twice: the last of a name is the one the game plays) */
        if (strncasecmp(nm, pre, strlen(pre)) || lump_find(&w, nm) != (int)i || !lump_music(&w, i))
            continue;
        doom_label(nm, heretic, lab, sizeof lab);
        push_lump(L, path, &w, i, lab);
    }
    wad_close(&w);
}

/* a text lump, 0-terminated */
static char *lump_text(const wad *w, const char *name)
{
    int i = lump_find(w, name);
    if (i < 0)
        return NULL;
    unsigned off = rd32(w->dir + 16 * i), len = rd32(w->dir + 16 * i + 4);
    if (len > (1u << 20))
        return NULL;
    char *t = (char *)read_at(w->f, off, len + 1);
    if (t)
        t[len] = 0;
    return t;
}

/* Hexen's maps: SNDINFO's "$MAP N LUMP" the music, MAPINFO's "map N "NAME"" the name; Deathkings'
 * WAD has its own two lumps, the music itself in Hexen's (BASE) */
static void scan_hexen(const char *path, const char *base, ilist *L)
{
    wad g, b;
    if (!wad_open(&g, path))
        return;
    int own = !base || !strcmp(base, path);
    if (!own && !wad_open(&b, base)) {
        wad_close(&g);
        return;
    }
    wad *src[2] = { &g, own ? &g : &b };
    char *si = lump_text(&g, "SNDINFO"), *mi = lump_text(&g, "MAPINFO");
    char names[100][64];
    memset(names, 0, sizeof names);
    char *save = NULL;
    for (char *l = mi ? strtok_r(mi, "\r\n", &save) : NULL; l; l = strtok_r(NULL, "\r\n", &save)) {
        int num;
        char nm[64];
        if (sscanf(l, " %*[mM]%*[aA]%*[pP] %d \"%63[^\"]\"", &num, nm) == 2 && num >= 0 && num < 100)
            title_case(nm, names[num], sizeof names[num]);
    }
    struct { int num; char lump[9]; } maps[100];
    int nmaps = 0;
    for (char *l = si ? strtok_r(si, "\r\n", &save) : NULL; l && nmaps < 100; l = strtok_r(NULL, "\r\n", &save)) {
        int num;
        char lump[16];
        /* (map 0: the pieces no map plays, the title's and the like: EXTRA below) */
        if (sscanf(l, " $%*[mM]%*[aA]%*[pP] %d %15s", &num, lump) == 2 && num > 0 && num < 100 && strlen(lump) <= 8) {
            maps[nmaps].num = num;
            snprintf(maps[nmaps].lump, sizeof maps[nmaps].lump, "%s", lump);
            nmaps++;
        }
    }
    for (int i = 1; i < nmaps; i++)         /* by the map's number */
        for (int k = i; k > 0 && maps[k].num < maps[k - 1].num; k--) {
            __typeof__(maps[0]) t = maps[k];
            maps[k] = maps[k - 1], maps[k - 1] = t;
        }
    int first = L->n;
    for (int m = 0; m < nmaps; m++) {
        int dup = 0;
        for (int k = first; k < L->n; k++)
            dup |= !strcasecmp(L->v[k].key, maps[m].lump);
        for (int s = 0; !dup && s < 2; s++) {
            int i = lump_find(src[s], maps[m].lump);
            if (i < 0 || !lump_music(src[s], (unsigned)i))
                continue;
            char lab[80];
            if (names[maps[m].num][0])
                snprintf(lab, sizeof lab, "%s", names[maps[m].num]);
            else
                snprintf(lab, sizeof lab, "Map %d", maps[m].num);
            push_lump(L, s && !own ? base : path, src[s], (unsigned)i, lab);
            break;
        }
    }
    /* the pieces of the game's own that no map names: the title's, the intermissions' */
    static const struct { const char *lump, *label; } EXTRA[] = {
        { "HEXEN", "Title" }, { "HUB", "Hub" }, { "HALL", "Hall" }, { "ORB", "Orb" }, { "CHESS", "Chess" },
    };
    for (size_t e = 0; own && e < sizeof EXTRA / sizeof EXTRA[0]; e++) {
        int i = lump_find(&g, EXTRA[e].lump), dup = 0;
        for (int k = first; k < L->n; k++)
            dup |= !strcasecmp(L->v[k].key, EXTRA[e].lump);
        if (i >= 0 && !dup && lump_music(&g, (unsigned)i))
            push_lump(L, path, &g, (unsigned)i, EXTRA[e].label);
    }
    free(si);
    free(mi);
    if (!own)
        wad_close(&b);
    wad_close(&g);
}

/* Duke Nukem 3D's GRP: its .MID files, by name */
/* ---- a Dreamcast disc's music: CRI ADX (gibletto's ports, 0.21.0) ----------------------------
 * Marvel vs. Capcom 2's disc holds its music as ADX files at its top (ADX_*.BIN): CRI's ADPCM, a
 * big-endian header (0x8000, the offset of its "(c)CRI" before the data, the encoding 3, 18-byte
 * blocks, 4 bits a sample, the channels, the rate, the samples, the high-pass frequency the
 * predictor's coefficients come from, the version, and in a long enough header the loop: its first
 * and its end sample), then per channel blocks of a 16-bit scale and 32 samples of 4 bits each,
 * each the nibble times the scale plus the prediction from the two before. The list in the game's
 * order, each by what it plays where the file's name says; a name not in it shows as itself. Capcom
 * vs. SNK 2's disc the same, with names of its own. */
typedef struct { const char *file, *label; } adx_name;
/* (the stages by the names players know them by: the game has no soundtrack album) */
static const adx_name ADX_MVC2[] = {
    { "ADX_CAPL", "Capcom logo" }, { "ADX_OPEN", "Opening" }, { "ADX_MENU", "Menu" }, { "ADX_SELC", "Character select" },
    { "ADX_S000", "Airship stage" }, { "ADX_S010", "Desert stage" }, { "ADX_S020", "Factory stage" },
    { "ADX_S030", "Carnival stage" }, { "ADX_S040", "Swamp stage" }, { "ADX_S050", "Cave stage" },
    { "ADX_S060", "Clock tower stage" }, { "ADX_S070", "River stage" }, { "ADX_S080", "Abyss stage 1" },
    { "ADX_S090", "Abyss stage 2" }, { "ADX_S0A0", "Abyss stage 3" }, { "ADX_S0B0", "Training stage" },
    { "ADX_HERE", "New challenger" }, { "ADX_WINS", "Win" }, { "ADX_CONT", "Continue" }, { "ADX_OVER", "Game over" },
    { "ADX_RANK", "Ranking" }, { "ADX_STAF", "Staff roll" }, { "ADX_NETW", "Network" }, { NULL, NULL },
};
/* Capcom vs. SNK 2's (its Japanese disc, T-1249M): the stages by their place and the piece's title on the game's
 * soundtrack album (CPCA-1055), which has none for the roof in Osaka and the training stage */
static const adx_name ADX_CVS2[] = {
    { "ADX_OPEN", "Opening" }, { "ADX_MENU", "Menu" }, { "ADX_GRV", "Groove select" }, { "ADX_RATO", "Ratio select" },
    { "ADX_SEL1", "Character select 1" }, { "ADX_SEL2", "Character select 2" }, { "ADX_VS", "VS" },
    { "ADX_ST00", "Aomori: NEBUTA" }, { "ADX_ST01", "Shanghai: Wicked Fight" }, { "ADX_ST02", "Nairobi: Find your way" },
    { "ADX_ST03", "Kinderdijk: Fight with the wind" }, { "ADX_ST04", "London: This is true love makin'" },
    { "ADX_ST05", "Barentsburg: Happiness" }, { "ADX_ST06", "New York: Stimulation" }, { "ADX_ST07", "Osaka: Wipe out" },
    { "ADX_ST08", "Osaka, the roof" }, { "ADX_ST09", "Shin Gouki: Theme of GOUKI remix" },
    { "ADX_ST0A", "God Rugal: The lord GOD" }, { "ADX_ST0B", "Training stage" },
    { "ADX_FNAL", "Final battle" }, { "ADX_HER1", "New challenger 1" }, { "ADX_HER2", "New challenger 2" },
    { "ADX_WIN1", "Win 1" }, { "ADX_WIN2", "Win 2" }, { "ADX_WIN3", "Win 3" }, { "ADX_WIN4", "Win 4" },
    { "ADX_WIN5", "Win 5" }, { "ADX_CONT", "Continue" }, { "ADX_OVER", "Game over" }, { "ADX_NAME", "Name entry" },
    { "ADX_RANK", "Ranking" }, { "ADX_END1", "Ending 1" }, { "ADX_END2", "Ending 2" }, { "ADX_ROLL", "Staff roll" },
    { "ADX_DM01", "Story 1" }, { "ADX_DM02", "Story 2" }, { "ADX_NEWS", "News" }, { "ADX_NOIS", "Win screen noise" },
    { NULL, NULL },
};
/* Capcom vs. SNK Pro's (its Japanese disc, T-1247M): the names its own options menu shows for them (Sound test), in its
 * order, the older games' versions of the stages' pieces after the new ones; the last three, which it doesn't list, by
 * where the game plays them */
static const adx_name ADX_CVSPRO[] = {
    { "ADX_0000", "Ryu's stage: fist explosion" }, { "ADX_0100", "Sagat's stage: naked blow" },
    { "ADX_0200", "Final Fight stage: needle" }, { "ADX_0300", "Capcom stage: keep my fire" },
    { "ADX_0A00", "Osaka stage: o-s-a-k-a" }, { "ADX_0500", "Terry's stage: higher and higher" },
    { "ADX_0600", "Pao Pao Cafe: sonic party" }, { "ADX_0700", "Sakazaki's stage: scrap beats" },
    { "ADX_0800", "SNK stage: B.B" }, { "ADX_0400", "Vega's stage: sign" },
    { "ADX_0900", "Geese's stage: vigor force" }, { "ADX_0C00", "Morrigan's stage: deserted chateau remix" },
    { "ADX_0B00", "Nakoruru's stage: silent hill" }, { "ADX_0D00", "Gouki's stage: worth of my fist" },
    { "ADX_1F00", "Ayutthaya ruins: S.F.2 Ryu's stage remix" }, { "ADX_0E00", "Final round: to the limit" },
    { "ADX_0F00", "Hurry up!" }, { "ADX_1000", "Opening: future legend" }, { "ADX_1100", "Player select 1" },
    { "ADX_1200", "Player select 2" }, { "ADX_1300", "Win" }, { "ADX_1400", "Ending 1" }, { "ADX_1500", "Ending 2" },
    { "ADX_1700", "Staff roll" }, { "ADX_1800", "Ranking" }, { "ADX_1900", "Continue" }, { "ADX_1A00", "Game over" },
    { "ADX_1B00", "Capcom logo" }, { "ADX_1C00", "Name entry" }, { "ADX_1D00", "Menu 1" }, { "ADX_1E00", "Menu 2" },
    { "ADX_0001", "Ryu's stage, from S.F.2" }, { "ADX_0101", "Sagat's stage, from S.F.2" },
    { "ADX_0201", "Final Fight stage, from Final Fight" }, { "ADX_0301", "Capcom stage, S.F.2's opening" },
    { "ADX_0501", "Terry's stage, from Garou Densetsu Special" }, { "ADX_0601", "Pao Pao Cafe, from Garou Densetsu" },
    { "ADX_0701", "Sakazaki's stage, from Ryuuko no Ken" }, { "ADX_0801", "SNK stage, from K.O.F. '94" },
    { "ADX_0401", "Vega's stage, from S.F.2" }, { "ADX_0901", "Geese's stage, from Garou Densetsu" },
    { "ADX_0C01", "Morrigan's stage, from Vampire" }, { "ADX_0B01", "Nakoruru's stage, from Samurai Spirits" },
    { "ADX_0D01", "Gouki's stage, from S.S.F.2X" }, { "ADX_0302", "Capcom stage's demo" },
    { "ADX_2100", "Network: rank up" }, { "ADX_2200", "Network: rank down" }, { NULL, NULL },
};

typedef struct {
    gd *g;
    const char *disc;
    ilist *L;
    const adx_name *names;              /* the game's (NULL-ended) */
} adxscan;

static void adx_found(const char *name, const gd_file *f, void *ctx)
{
    adxscan *s = ctx;
    uint8_t h[16];
    if (gd_read(s->g, f, 0, h, sizeof h) != sizeof h || h[0] != 0x80 || h[1] != 0 || h[4] != 3 || h[5] != 18 ||
        h[6] != 4 || (h[7] != 1 && h[7] != 2))
        return;
    char base[64];
    snprintf(base, sizeof base, "%s", name);
    char *dot = strrchr(base, '.');
    if (dot)
        *dot = 0;
    int nn = 0, k;
    while (s->names[nn].file)
        nn++;
    for (k = 0; k < nn && strcasecmp(base, s->names[k].file); k++)
        ;
    if (k == nn && s->names == ADX_CVSPRO)
        return;                         /* the announcer's lines (ADX_VO00 and on), two pieces the game never plays */
    item *it = push(s->L);
    if (!it)
        return;
    snprintf(it->t.label, sizeof it->t.label, "%s", k < nn ? s->names[k].label : base);
    snprintf(it->key, sizeof it->key, "%03d %s", k, base);
    snprintf(it->nm, sizeof it->nm, "%s", base);
    it->t.adx = 1;
    if (f->path[0]) {                   /* the disc's files: a file of its own */
        it->t.kind = MT_FILE;
        snprintf(it->t.path, sizeof it->t.path, "%s", f->path);
    } else {
        it->t.kind = MT_GD;
        snprintf(it->t.path, sizeof it->t.path, "%s", s->disc);
        it->t.off = f->lba;
    }
    it->t.len = f->size;
}

static void scan_adx(const char *disc, const char *id, ilist *L)
{
    gd *g = gd_open(disc);
    if (!g)
        g = gd_files(disc);             /* a folder of an arcade disc's files (Border Down's romfs) */
    if (!g)
        return;
    int first = L->n;
    adxscan s = { g, disc, L, !strcmp(id, "cvs2") ? ADX_CVS2 : !strcmp(id, "cvspro") ? ADX_CVSPRO : ADX_MVC2 };
    gd_each(g, "", "ADX_*.BIN", adx_found, &s);
    gd_each(g, "", "*.ADX", adx_found, &s);
    gd_close(g);
    qsort(L->v + first, (size_t)(L->n - first), sizeof *L->v, by_key);
}

/* The PC game's GMD files wrap a Standard MIDI File in a short iMUSE header: "MIDI" and its length, then
 * an "MDpg" chunk whose length differs (the MIDI file begins at byte 30 in most pieces, a few bytes
 * earlier or later in the opening's, some cutscenes' and the ending's). The few files of under a kilobyte
 * are sketches of some notes. */
#define DF_MIN_GMD 1024
static void scan_df(const char *path, ilist *L)
{
    FILE *f = fopen(path, "rb");
    if (!f)
        return;
    unsigned count;
    df_entry *entries = df_directory(f, &count);
    for (unsigned i = 0; i < count; i++) {
        df_entry *e = entries + i;
        char *dot = strrchr(e->name, '.');
        uint8_t h[128];
        unsigned at = 8;
        if (!dot || strcasecmp(dot, ".GMD") || e->len < DF_MIN_GMD || e->len > (1u << 20) ||
            fseek(f, e->off, SEEK_SET) || fread(h, 1, sizeof h, f) != sizeof h || memcmp(h, "MIDI", 4))
            continue;
        if (!memcmp(h + at, "MDpg", 4) && be32(h + at + 4) <= sizeof h - 20)
            at += 8 + be32(h + at + 4);
        if (memcmp(h + at, "MThd", 4))
            continue;
        item *it = push(L);
        if (!it)
            break;
        *dot = 0;
        title_case(e->name, it->t.label, sizeof it->t.label);
        snprintf(it->nm, sizeof it->nm, "%s", e->name);
        snprintf(it->t.path, sizeof it->t.path, "%s", path);
        it->t.kind = MT_RANGE;
        it->t.off = e->off + at;
        it->t.len = e->len - at;
        it->t.midi = 1;
    }
    free(entries);
    fclose(f);
}

static void scan_grp(const char *path, int midi_ok, ilist *L)
{
    if (!midi_ok)
        return;
    FILE *f = fopen(path, "rb");
    uint8_t h[16], *d = NULL;
    if (!f)
        return;
    if (fread(h, 1, 16, f) == 16 && !memcmp(h, "KenSilverman", 12) && rd32(h + 12) <= 65536 &&
        (d = read_at(f, 16, rd32(h + 12) * 16u))) {
        unsigned cnt = rd32(h + 12);
        unsigned long off = 16 + cnt * 16UL;
        int first = L->n;
        for (unsigned i = 0; i < cnt; i++) {
            unsigned len = rd32(d + 16 * i + 12);
            char nm[13];
            snprintf(nm, sizeof nm, "%.12s", (const char *)d + 16 * i);
            if (track_kind(nm) == 2 && len >= 16) {
                item *it = push(L);
                if (!it)
                    break;
                char b[16], lab[80];
                snprintf(b, sizeof b, "%s", nm);
                *strrchr(b, '.') = 0;
                title_case(b, lab, sizeof lab);
                snprintf(it->t.path, sizeof it->t.path, "%s", path);
                snprintf(it->t.label, sizeof it->t.label, "%s", lab);
                snprintf(it->key, sizeof it->key, "%s", nm);
                snprintf(it->nm, sizeof it->nm, "%s", b);
                it->t.kind = MT_RANGE;
                it->t.off = off, it->t.len = len;
                it->t.midi = 1;
            }
            off += len;
        }
        qsort(L->v + first, (size_t)(L->n - first), sizeof *L->v, by_key);
    }
    free(d);
    fclose(f);
}

/* Blood's music: the .MID entries of its resource file (SOUNDS.RFF; Monolith's RFF, as NBlood's resource.cpp reads
 * it). A header of 32 bytes: "RFF" 0x1A, the version (0x200, 0x300, 0x301), at 8 where the directory is, at 12 its
 * entries' number. The directory: 48 bytes an entry, at 16 its offset, 20 its size, 32 its flags, 33 its type
 * (3 letters), 36 its name (8). From version 3.0 the directory is enciphered: each byte XOR half a 16-bit key that
 * grows by one a byte, begun at the directory's offset (3.0) or twice it (3.1). An entry with flag 0x10 has its
 * first 256 bytes enciphered the same way from key 0 (mtrack.rff: open_track undoes it) */
static void rff_crypt(uint8_t *p, size_t n, unsigned key)
{
    for (size_t i = 0; i < n; i++, key++)
        p[i] ^= (uint8_t)((key & 0xffff) >> 1);
}

static void scan_rff(const char *path, ilist *L)
{
    FILE *f = fopen(path, "rb");
    uint8_t h[32], *d = NULL;
    struct stat st;
    if (!f)
        return;
    if (!fstat(fileno(f), &st) && fread(h, 1, 32, f) == 32 && !memcmp(h, "RFF\x1a", 4) && rd32(h + 12) <= 65536 &&
        (d = read_at(f, rd32(h + 8), rd32(h + 12) * 48u))) {
        unsigned ver = rd16(h + 4), cnt = rd32(h + 12);
        if (ver >= 0x300)
            rff_crypt(d, cnt * 48u, rd32(h + 8) * (1 + (ver & 0xff)));
        int first = L->n;
        for (unsigned i = 0; i < cnt; i++) {
            const uint8_t *e = d + 48 * i;
            unsigned off = rd32(e + 16), len = rd32(e + 20);
            uint8_t m[4];
            if (strncasecmp((const char *)e + 33, "MID", 3) || len < 16 || (long long)off + len > st.st_size ||
                fseek(f, off, SEEK_SET) || fread(m, 1, 4, f) != 4)
                continue;
            if (e[32] & 0x10)
                rff_crypt(m, 4, 0);
            if (memcmp(m, "MThd", 4))
                continue;
            item *it = push(L);
            if (!it)
                break;
            char b[9];
            snprintf(b, sizeof b, "%.8s", (const char *)e + 36);
            title_case(b, it->t.label, sizeof it->t.label);
            snprintf(it->t.path, sizeof it->t.path, "%s", path);
            snprintf(it->key, sizeof it->key, "%s", b);
            snprintf(it->nm, sizeof it->nm, "%s", b);
            it->t.kind = MT_RANGE;
            it->t.off = off, it->t.len = len;
            it->t.midi = 1;
            it->t.rff = (e[32] & 0x10) != 0;
        }
        qsort(L->v + first, (size_t)(L->n - first), sizeof *L->v, by_key);
    }
    free(d);
    fclose(f);
}

/* Ikaruga (hust's port): its music is no audio file but sequences that the arcade's sound driver plays on its sound
 * chip (the AICA), so its port's ikaruga-music plays them, the driver on the chip emulated as in the game, beside it
 * in bin/. Its list ("-l": a line a piece, its number, length and fade in ms, its name) in the port's order.
 * Under Defeat (his port too) has underdefeat-music in the same place, which plays the disc's ADX files with
 * their loops the same way. The program found: 1 Ikaruga's, 2 Under Defeat's, 0 none (out Ikaruga's then) */
static int ika_exe(const char *disc, char *out, size_t n)
{
    static const char *const PROG[] = { "ikaruga-music", "underdefeat-music" };
    char up[600];
    snprintf(up, sizeof up, "%s", disc);
    for (int k = 0; k < 2; k++) {       /* data/romfs: the game's folder two up */
        char *sl = strrchr(up, '/');
        if (sl)
            *sl = 0;
    }
    for (int k = 0; k < 2; k++) {
        snprintf(out, n, "%s/bin/%s", up, PROG[k]);
        if (access(out, X_OK) == 0)
            return k + 1;
    }
    snprintf(out, n, "%s/bin/%s", up, PROG[0]);
    return 0;
}

/* a port's music program's list ("-l": a line a piece, its number, length and fade in ms, its name) for the
 * file or folder at path: Ikaruga's ikaruga-music (aica), Tyrian's tyrian-music (tyr 1) or Homeworld's
 * homeworld-music (tyr 2) */
static void scan_prog(const char *exe, const char *path, int tyr, ilist *L)
{
    if (access(exe, X_OK) != 0)
        return;
    int pfd[2];
    if (pipe(pfd) != 0)
        return;
    fcntl(pfd[0], F_SETFD, FD_CLOEXEC);
    char *argv[] = { (char *)exe, (char *)path, "-l", NULL };
    posix_spawn_file_actions_t fa;
    posix_spawn_file_actions_init(&fa);
    posix_spawn_file_actions_adddup2(&fa, pfd[1], 1);
    posix_spawn_file_actions_addclose(&fa, pfd[1]);
    pid_t pid;
    int r = posix_spawn(&pid, exe, &fa, NULL, argv, NULL);
    posix_spawn_file_actions_destroy(&fa);
    close(pfd[1]);
    if (r != 0) {
        close(pfd[0]);
        return;
    }
    FILE *f = fdopen(pfd[0], "r");
    char line[200];
    int k = 0;
    while (f && fgets(line, sizeof line, f)) {
        int num;
        unsigned ms, fade;
        char name[80];
        if (sscanf(line, "%d %u %u %79[^\n]", &num, &ms, &fade, name) != 4 || num < 1 || ms == 0)
            continue;
        item *it = push(L);
        if (!it)
            break;
        it->t.aica = (unsigned char)!tyr, it->t.tyr = (unsigned char)tyr;
        it->t.kind = MT_FILE;
        snprintf(it->t.path, sizeof it->t.path, "%s", path);
        it->t.off = (unsigned long)num;
        it->t.len = ms, it->t.ulen = fade;
        snprintf(it->t.label, sizeof it->t.label, "%s", name);
        snprintf(it->nm, sizeof it->nm, "%s", name);
        snprintf(it->key, sizeof it->key, "%03d", k++);
    }
    if (f)
        fclose(f);
    else
        close(pfd[0]);
    waitpid(pid, NULL, 0);
}

static void scan_ika(const char *disc, ilist *L)
{
    char exe[700];
    int first = L->n, which = ika_exe(disc, exe, sizeof exe);
    scan_prog(exe, disc, 0, L);
    for (int i = first; which == 2 && i < L->n; i++)
        L->v[i].t.aica = 2;
}

/* ---- a CRI AFS archive's music (Crazy Taxi's Dreamcast disc, Chaos Field) ---------------------
 * "AFS", the number of its entries, then each one's offset and length. The entries are ADX (above), without
 * names: the list has those of AFS_MIN_S seconds and more, the shorter ones being jingles */
#define AFS_MIN_S 20
static void scan_afs(const char *path, ilist *L)
{
    FILE *f = fopen(path, "rb");
    uint8_t h[8], *tab = NULL;
    unsigned n = 0;
    if (!f)
        return;
    if (fread(h, 1, 8, f) == 8 && !memcmp(h, "AFS", 4) && (n = rd32(h + 4)) > 0 && n <= 4096 &&
        (tab = read_at(f, 8, n * 8u)))
        for (unsigned i = 0; i < n; i++) {
            unsigned off = rd32(tab + 8 * i), len = rd32(tab + 8 * i + 4);
            uint8_t a[16];
            if (len < 64 || fseek(f, (long)off, SEEK_SET) != 0 || fread(a, 1, 16, f) != 16 || a[0] != 0x80 || a[1] != 0 ||
                a[4] != 3 || a[5] != 18 || a[6] != 4 || (a[7] != 1 && a[7] != 2) || !be32(a + 8) ||
                be32(a + 12) / be32(a + 8) < AFS_MIN_S)
                continue;
            item *it = push(L);
            if (!it)
                break;
            snprintf(it->t.path, sizeof it->t.path, "%s", path);
            snprintf(it->t.label, sizeof it->t.label, "Song %u", i + 1);
            snprintf(it->nm, sizeof it->nm, "%u", i);
            it->t.kind = MT_RANGE;
            it->t.adx = 1;
            it->t.off = off, it->t.len = len;
        }
    free(tab);
    fclose(f);
}

/* ---- a GameMaker game's music (Maldita Castilla, Bar Hop) --------------------------------------
 * The game's data file (game.droid) is an IFF: "FORM", then chunks of a name, a length and that many bytes.
 * SOND lists the sounds: a count and that many offsets, at each the offset of its name (a string, its length in
 * the four bytes before it) and, in the ninth word, the number of its audio. AUDO holds the audio the same way:
 * a count, the offsets, at each a length and the bytes. The music: the sounds named msc_... (Maldita Castilla) or
 * game_... (Bar Hop, whose effects are snd_...), Ogg Vorbis */
static void scan_gm(const char *path, ilist *L)
{
    FILE *f = fopen(path, "rb");
    uint8_t h[40], *sp = NULL, *ap = NULL;
    struct stat st;
    if (!f)
        return;
    if (fstat(fileno(f), &st) != 0 || fread(h, 1, 8, f) != 8 || memcmp(h, "FORM", 4))
        goto out;
    unsigned long pos = 8, sond = 0, audo = 0;
    while (pos + 8 <= (unsigned long)st.st_size && fseek(f, (long)pos, SEEK_SET) == 0 && fread(h, 1, 8, f) == 8) {
        if (!memcmp(h, "SOND", 4))
            sond = pos + 8;
        else if (!memcmp(h, "AUDO", 4))
            audo = pos + 8;
        pos += 8ul + rd32(h + 4);
    }
    unsigned sn = 0, an = 0;
    if (!sond || !audo || fseek(f, (long)sond, SEEK_SET) != 0 || fread(h, 1, 4, f) != 4 || (sn = rd32(h)) == 0 ||
        sn > 65536 || !(sp = read_at(f, sond + 4, sn * 4u)) || fseek(f, (long)audo, SEEK_SET) != 0 ||
        fread(h, 1, 4, f) != 4 || (an = rd32(h)) == 0 || an > 65536 || !(ap = read_at(f, audo + 4, an * 4u)))
        goto out;
    for (unsigned i = 0; i < sn; i++) {
        char name[64];
        unsigned so = rd32(sp + 4 * i), no, nl, id, ao, len;
        if (fseek(f, (long)so, SEEK_SET) != 0 || fread(h, 1, 36, f) != 36 || (no = rd32(h)) < 4 ||
            (id = rd32(h + 32)) >= an || fseek(f, (long)no - 4, SEEK_SET) != 0 || fread(h, 1, 4, f) != 4 ||
            (nl = rd32(h)) < 5 || nl >= sizeof name || fread(name, 1, nl, f) != nl)
            continue;
        name[nl] = 0;
        ao = rd32(ap + 4 * id);
        int pre = !strncmp(name, "msc_", 4) ? 4 : !strncmp(name, "game_", 5) ? 5 : 0;
        if (!pre || fseek(f, (long)ao, SEEK_SET) != 0 || fread(h, 1, 8, f) != 8 ||
            (len = rd32(h)) < MIN_AUDIO || len > (64u << 20) || memcmp(h + 4, "OggS", 4) ||
            (unsigned long long)ao + 4 + len > (unsigned long long)st.st_size)
            continue;
        item *it = push(L);
        if (!it)
            break;
        /* msc_town_of_tolomera_1: Town of Tolomera 1 */
        char up[64];
        size_t k = 0;
        for (const char *c = name + pre; *c; c++)
            up[k++] = *c == '_' ? ' ' : (char)toupper((unsigned char)*c);
        up[k] = 0;
        title_case(up, it->t.label, sizeof it->t.label);
        snprintf(it->nm, sizeof it->nm, "%s", name);
        snprintf(it->t.path, sizeof it->t.path, "%s", path);
        it->t.kind = MT_RANGE;
        it->t.fmt = MF_OGG;
        it->t.off = ao + 4, it->t.len = len;
    }
out:
    free(sp);
    free(ap);
    fclose(f);
}

/* ---- Touhou 7's music (Perfect Cherry Blossom) -------------------------------------------------
 * thbgm.dat holds every piece as plain sound (16-bit stereo, 44100 Hz), one after the other. Where each lies
 * says thbgm.fmt, a file of the game's archive th07.dat: records of 52 bytes, a name (th07_01.wav), the piece's
 * offset in thbgm.dat, a word not used here, the bytes before its loop, its length, and the sound's format.
 * The archive: "PBG4", the number of files, the offset and the unpacked size of its table, which lies packed
 * at its end: per file a name, its offset, its unpacked size and a zero. A file's packed bytes reach to the
 * next one's offset. Packed is the games' LZSS: bits from each byte's top, 1 and a byte, or 0, 13 bits of a
 * place in the last 8192 bytes (0: the end) and 4 bits of a length less 3 */
static uint8_t *th_unlz(const uint8_t *src, size_t n, size_t usz)
{
    uint8_t *out = malloc(usz ? usz : 1), dict[0x2000] = { 0 };
    size_t o = 0, bit = 0;
    unsigned di = 1;
    if (!out)
        return NULL;
#define TH_BITS(k, v) do { v = 0; for (int q_ = 0; q_ < (k); q_++, bit++) \
        v = v << 1 | (bit >> 3 < n ? src[bit >> 3] >> (7 - (bit & 7)) & 1u : 0u); } while (0)
    while (o < usz && bit >> 3 < n) {
        unsigned flag, c, off, len;
        TH_BITS(1, flag);
        if (flag) {
            TH_BITS(8, c);
            out[o++] = dict[di] = (uint8_t)c;
            di = (di + 1) & 0x1fff;
            continue;
        }
        TH_BITS(13, off);
        if (!off)
            break;
        TH_BITS(4, len);
        for (len += 3; len && o < usz; len--, off++) {
            out[o++] = dict[di] = dict[off & 0x1fff];
            di = (di + 1) & 0x1fff;
        }
    }
#undef TH_BITS
    if (o != usz) {
        free(out);
        return NULL;
    }
    return out;
}

static void scan_th7(const char *bgm, const char *dat, ilist *L)
{
    FILE *f = fopen(dat, "rb");
    uint8_t h[16], *pk = NULL, *tab = NULL, *fmt = NULL;
    struct stat st, sb;
    if (!f)
        return;
    if (fstat(fileno(f), &st) != 0 || stat(bgm, &sb) != 0 || fread(h, 1, 16, f) != 16 || memcmp(h, "PBG4", 4))
        goto out;
    unsigned cnt = rd32(h + 4), toff = rd32(h + 8), tsz = rd32(h + 12), fsz = 0;
    if (!cnt || cnt > 4096 || toff < 16 || toff >= (unsigned long)st.st_size || tsz < 13 || tsz > (1u << 20) ||
        (unsigned long)st.st_size - toff > (4u << 20) || !(pk = read_at(f, toff, (size_t)st.st_size - toff)) ||
        !(tab = th_unlz(pk, (size_t)st.st_size - toff, tsz)))
        goto out;
    free(pk);
    pk = NULL;
    for (unsigned i = 0, p = 0; i < cnt && p < tsz; i++) {
        const char *name = (const char *)tab + p;
        size_t nl = strnlen(name, tsz - p);
        if (p + nl + 13 > tsz)
            break;
        unsigned off = rd32(tab + p + nl + 1), sz = rd32(tab + p + nl + 5);
        p += (unsigned)nl + 13;
        if (strcasecmp(name, "thbgm.fmt"))
            continue;
        /* its packed bytes: up to the next file, the table after the last */
        unsigned end = toff;
        size_t nn = p < tsz ? strnlen((const char *)tab + p, tsz - p) : 0;
        if (i + 1 < cnt && p + nn + 13 <= tsz)
            end = rd32(tab + p + nn + 1);
        if (end > off && end <= toff && sz >= 52 && sz <= 65536 && (pk = read_at(f, off, end - off)))
            fmt = th_unlz(pk, end - off, sz), fsz = sz;
        break;
    }
    for (unsigned r = 0; fmt && r + 52 <= fsz && fmt[r]; r += 52) {
        const uint8_t *e = fmt + r;
        unsigned start = rd32(e + 16), intro = rd32(e + 24), len = rd32(e + 28);
        /* plain 16-bit stereo at 44100 Hz, whole frames, inside the file */
        if (rd16(e + 32) != 1 || rd16(e + 34) != 2 || rd32(e + 36) != 44100 || rd16(e + 46) != 16 || len < 4 * 44100 ||
            (len & 3) || (unsigned long long)start + len > (unsigned long long)sb.st_size)
            continue;
        item *it = push(L);
        if (!it)
            break;
        char name[17];
        snprintf(name, sizeof name, "%.16s", (const char *)e);
        own_name(name, it->nm, sizeof it->nm);
        file_label(name, it->t.label, sizeof it->t.label);
        snprintf(it->t.path, sizeof it->t.path, "%s", bgm);
        it->t.kind = MT_RANGE;
        it->t.pcm = 44100;
        it->t.fmt = MF_WAV;
        it->t.off = start, it->t.len = len, it->t.ulen = intro < len ? intro & ~3u : 0;
    }
out:
    free(pk);
    free(tab);
    free(fmt);
    fclose(f);
}

/* ---- Cave Story's songs: the .org files of data/org, which organya.h plays ---------------------- */
static void scan_org(const char *path, ilist *L)
{
    DIR *d = opendir(path);
    if (!d)
        return;
    char wt[1100];
    snprintf(wt, sizeof wt, "%s/../wavetable.dat", path);
    int first = L->n;
    struct dirent *e;
    while (access(wt, R_OK) == 0 && (e = readdir(d))) {
        const char *x = strrchr(e->d_name, '.');
        if (e->d_name[0] == '.' || !x || strcasecmp(x, ".org"))
            continue;
        item *it = push(L);
        if (!it)
            break;
        snprintf(it->t.path, sizeof it->t.path, "%.*s/%s", (int)(sizeof it->t.path - 260), path, e->d_name);
        snprintf(it->key, sizeof it->key, "%.199s", e->d_name);
        own_name(e->d_name, it->nm, sizeof it->nm);
        file_label(e->d_name, it->t.label, sizeof it->t.label);
        it->t.kind = MT_FILE;
        it->t.org = 1;
    }
    closedir(d);
    qsort(L->v + first, (size_t)(L->n - first), sizeof *L->v, by_key);
}

/* ---- a Godot game's music (Donut Dodo, Cash Cow DX): the Ogg Vorbis pieces of its .pck -----------
 * godotpck.h finds them. Godot 3's is the .ogg file itself, a range of the .pck. Godot 4's is the import's
 * resource, which open_track turns back into an Ogg file. The label: the piece's own name as a title, a level's
 * music without the "loop" its file is called by */
typedef struct {
    ilist *L;
    const char *path;
} pck_ctx;

static void pck_found(const gdp_piece *p, void *ctx)
{
    pck_ctx *c = ctx;
    item *it = push(c->L);
    if (!it)
        return;
    char up[64];
    size_t k = 0;
    for (const char *q = p->name; *q && k + 1 < sizeof up; q++)
        up[k++] = *q == '_' ? ' ' : (char)toupper((unsigned char)*q);
    up[k] = 0;
    if (k > 5 && !strcmp(up + k - 5, " LOOP"))
        up[k - 5] = 0;
    title_case(up, it->t.label, sizeof it->t.label);
    snprintf(it->nm, sizeof it->nm, "%s", p->name);
    snprintf(it->key, sizeof it->key, "%s", p->name);
    snprintf(it->t.path, sizeof it->t.path, "%s", c->path);
    it->t.kind = MT_RANGE;
    it->t.fmt = MF_OGG;
    it->t.off = p->off, it->t.len = p->len;
}

static void scan_pcm(const char *path, unsigned rate, ilist *L)
{
    DIR *d = rate ? opendir(path) : NULL;
    if (!d)
        return;
    int first = L->n;
    struct dirent *e;
    while ((e = readdir(d))) {
        const char *dot = strrchr(e->d_name, '.');
        char p[1024];
        struct stat sb;
        snprintf(p, sizeof p, "%s/%s", path, e->d_name);
        if (e->d_name[0] == '.' || !dot || strcasecmp(dot, ".pcm") || stat(p, &sb) != 0 || !S_ISREG(sb.st_mode) ||
            sb.st_size < rate * 4LL || sb.st_size > rate * 4LL * 3600 || (sb.st_size & 3))
            continue;
        item *it = push(L);
        if (!it)
            break;
        snprintf(it->t.path, sizeof it->t.path, "%s", p);
        snprintf(it->key, sizeof it->key, "%s", e->d_name);
        own_name(e->d_name, it->nm, sizeof it->nm);
        file_label(e->d_name, it->t.label, sizeof it->t.label);
        it->t.kind = MT_RANGE;
        it->t.pcm = (unsigned short)rate;
        it->t.fmt = MF_WAV;
        it->t.len = it->t.ulen = (unsigned)sb.st_size;
    }
    closedir(d);
    qsort(L->v + first, (size_t)(L->n - first), sizeof *L->v, by_key);
}

static void scan_pck(const char *path, ilist *L)
{
    FILE *f = fopen(path, "rb");
    if (!f)
        return;
    int first = L->n;
    gdp_scan(f, pck_found, &(pck_ctx){ L, path });
    fclose(f);
    if (L->n - first > 1)
        qsort(L->v + first, (size_t)(L->n - first), sizeof *L->v, by_key);
}

/* where each game's music lies, in its data folder: sources between ';', each a kind and a place
 * (alternatives between '|', the first found counts):
 *   d  a folder of files          z  a folder's zip archives, their music/
 *   wd a Doom WAD (D_ lumps)      wh Heretic's WAD (MUS_)
 *   wx Hexen's WAD (GAME+BASE: the names in GAME, the music in BASE too)
 *   g  Duke Nukem 3D's GRP
 *   i  Ikaruga's or Under Defeat's disc folder, played by the port's own music program (scan_ika)
 *   t  Tyrian's music.mus, played by its port's tyrian-music (music_set_tyrian)
 *   hw Homeworld's HW_Music.wxd, played by its port's homeworld-music (music_set_homeworld)
 *   afs a CRI AFS archive of ADX pieces     gm  a GameMaker game's data file
 *   th7 Touhou 7's thbgm.dat (+ its archive, whose thbgm.fmt says where the pieces lie)
 *   org Cave Story's folder of Organya songs
 *   pcm:RATE a folder's .pcm files, sound without a header: 16-bit stereo at RATE Hz
 *   pck a Godot game's .pck (godotpck.h)
 * A place that is there but holds no music gives way to the next alternative.
 * A place that begins with '@' lies in the programs' folder (music_set_programs), not in the data folder:
 * "@neverball/data/bgm", the music of a title whose data comes with its program.
 * Not here: games whose music is no file but notes for a console's or an arcade board's sound chip with no
 * player of their own (Pilotwings 64, Animal Crossing, Giga Wing 2, Zero Gunner 2, Crazy Taxi's arcade
 * version) */
static const struct { const char *id, *src; } SRC[] = {
#include "gen/music_sources.inc"
#ifdef PND_OVERLAY
#include "overlay/music_src.inc"
#endif
};

/* ---- the tracks' titles -----------------------------------------------------------------------
 * Where a game's files say only a number, a map or a short file name, the titles the pieces have on the game's
 * soundtrack or in its composer's own lists: by the game and by the track's own name (item.nm: a file's or an
 * archive entry's without its ending, a WAD's lump, the name a port's music program lists), in either case. A
 * track the table does not name keeps the label its scan gave it. MN_ORDER: the named ones first, in the table's
 * order. MN_ONLY: the named ones alone (a folder that holds sounds too). */
typedef struct { const char *nm, *label; } mname;
enum { MN_ORDER = 1, MN_ONLY = 2 };
/* the titles' lists (tracks in ports/NAME/port.toml) and what goes by them */
#include "gen/music_names.inc"
#ifdef PND_OVERLAY
#include "overlay/music_names_defs.inc"
#endif
static const struct { const char *id; const mname *names; int flags; } NAMES[] = {
#include "gen/music_tables.inc"
#ifdef PND_OVERLAY
#include "overlay/music_names_rows.inc"
#endif
};

static void music_names(const char *id, ilist *L)
{
    for (size_t g = 0; g < sizeof NAMES / sizeof NAMES[0]; g++) {
        if (strcmp(NAMES[g].id, id))
            continue;
        const mname *N = NAMES[g].names;
        int flags = NAMES[g].flags, o = 0;
        for (int i = 0; i < L->n; i++) {
            int k = 0;
            while (N[k].nm && strcasecmp(N[k].nm, L->v[i].nm))
                k++;
            if (N[k].nm)
                snprintf(L->v[i].t.label, sizeof L->v[i].t.label, "%s", N[k].label);
            else if (flags & MN_ONLY)
                continue;
            if (flags & MN_ORDER)       /* (the ones not named after them, as they came) */
                snprintf(L->v[i].key, sizeof L->v[i].key, "%04d%04d", N[k].nm ? k : 9999, i);
            L->v[o++] = L->v[i];
        }
        L->n = o;
        if ((flags & MN_ORDER) && L->n > 1)
            qsort(L->v, (size_t)L->n, sizeof *L->v, by_key);
        return;
    }
}

int music_known(const char *id)
{
    for (size_t i = 0; i < sizeof SRC / sizeof SRC[0]; i++)
        if (!strcmp(SRC[i].id, id))
            return 1;
    return 0;
}

/* the tracks of one source: kind's scan of the place p (base: Hexen's second WAD, Touhou 7's archive) */
static void scan_source(const char *kind, unsigned rate, const char *p, const char *base, const char *id, int midi_ok,
                        ilist *L)
{
    int first = L->n;
    if (!strcmp(kind, "d"))
        scan_dir(p, midi_ok, L);
    else if (!strcmp(kind, "gob") && midi_ok)
        scan_df(p, L);
    else if (!strcmp(kind, "sni"))
        scan_mdk(p, L);
    else if (!strcmp(kind, "z"))
        scan_zips(p, midi_ok, L);
    else if (!strcmp(kind, "wd") && midi_ok)
        scan_wad(p, 0, L);
    else if (!strcmp(kind, "wh") && (midi_ok || opl_exe[0]))
        scan_wad(p, 1, L);
    else if (!strcmp(kind, "wx") && (midi_ok || opl_exe[0]))
        scan_hexen(p, base, L);
    else if (!strcmp(kind, "g"))
        scan_grp(p, midi_ok, L);
    else if (!strcmp(kind, "rff") && midi_ok)
        scan_rff(p, L);
    else if (!strcmp(kind, "a"))
        scan_adx(p, id, L);
    else if (!strcmp(kind, "i"))
        scan_ika(p, L);
    else if (!strcmp(kind, "t") && tyr_exe[0])
        scan_prog(tyr_exe, p, 1, L);
    else if (!strcmp(kind, "hw") && hw_exe[0])
        scan_prog(hw_exe, p, 2, L);
    else if (!strcmp(kind, "afs"))
        scan_afs(p, L);
    else if (!strcmp(kind, "gm"))
        scan_gm(p, L);
    else if (!strcmp(kind, "th7") && base)
        scan_th7(p, base, L);
    else if (!strcmp(kind, "org"))
        scan_org(p, L);
    else if (!strcmp(kind, "pck"))
        scan_pck(p, L);
    else if (!strcmp(kind, "pcm"))
        scan_pcm(p, rate, L);
    /* Heretic's and Hexen's music as their engine plays it: its OPL player (0.20.0) */
    if ((!strcmp(kind, "wh") || !strcmp(kind, "wx")) && opl_exe[0])
        for (int i = first; i < L->n; i++)
            L->v[i].t.opl = 1;
}

int music_tracks(const char *dir, const char *id, int midi_ok, mtrack **out)
{
    *out = NULL;
    const char *src = NULL;
    for (size_t i = 0; i < sizeof SRC / sizeof SRC[0]; i++)
        if (!strcmp(SRC[i].id, id))
            src = SRC[i].src;
    if (!src || !dir || !dir[0])
        return 0;
    ilist L = { 0 };
    char spec[256];
    snprintf(spec, sizeof spec, "%s", src);
    char *s1 = NULL;
    for (char *s = strtok_r(spec, ";", &s1); s; s = strtok_r(NULL, ";", &s1)) {
        char kind[12] = "", place[200] = "";
        if (sscanf(s, "%11s %199s", kind, place) != 2)
            continue;
        char *colon = strchr(kind, ':');
        unsigned rate = colon ? (unsigned)atoi(colon + 1) : 0;
        if (colon)
            *colon = 0;
        char base[200] = "", *plus = strchr(place, '+');
        if (plus) {
            snprintf(base, sizeof base, "%s", plus + 1);
            *plus = 0;
        }
        char p[1024] = "", bp[1024] = "", *s2 = NULL;
        if (base[0] && !ci_path(dir, base, bp, sizeof bp))
            continue;
        /* the first alternative that is there and holds music (a folder of music still being made is there
         * and empty: Abuse's music/fluidr3 before its first piece is done) */
        int first = L.n;
        for (char *alt = strtok_r(place, "|", &s2); alt && L.n == first; alt = strtok_r(NULL, "|", &s2)) {
            int prog = alt[0] == '@';
            if (prog && !prog_dir[0])
                continue;
            if (ci_path(prog ? prog_dir : dir, alt + prog, p, sizeof p))
                scan_source(kind, rate, p, base[0] ? bp : NULL, id, midi_ok, &L);
        }
    }
    music_names(id, &L);
    if (!L.n) {
        free(L.v);
        return 0;
    }
    mtrack *t = malloc((size_t)L.n * sizeof *t);
    for (int i = 0; t && i < L.n; i++)
        t[i] = L.v[i].t;
    int n = t ? L.n : 0;
    free(L.v);
    *out = t;
    return n;
}

/* ---- Doom's MUS as MIDI ----------------------------------------------------------------------
 * MUS (id's format for the Doom engine's games): a header ("MUS" 0x1A, the score's length and
 * start, channel counts, the instruments), then events of a byte each (bit 7: a delay follows; bits
 * 6-4 the event; 3-0 the channel) and their data: 0 release a note, 1 play one (bit 7 of its note:
 * a volume follows, which the channel keeps), 2 pitch wheel (0-255, 128 the middle), 3 a system
 * event (10 all sounds off, 11 all notes off, 12 mono, 13 poly, 14 reset), 4 a controller (0 the
 * instrument, then bank, modulation, volume, pan, expression, reverb, chorus, sustain, soft), 5 a
 * measure's end, 6 the score's end. The delay: 7 bits a byte, bit 7 set while more follow, in
 * 1/140 s. MUS channel 15 is the drums, MIDI's channel 10 (9 here); the others take MIDI's in the
 * order they are first used, past the drums'. Out: a MIDI file of one track, 70 ticks a quarter at
 * 120 beats a minute (140 ticks a second). */
typedef struct {
    uint8_t *d;
    size_t n, cap;
} buf;

static void put(buf *b, const void *p, size_t n)
{
    if (b->n + n > b->cap) {
        size_t cap = b->cap ? b->cap * 2 : 4096;
        while (cap < b->n + n)
            cap *= 2;
        uint8_t *d = realloc(b->d, cap);
        if (!d)
            return;
        b->d = d, b->cap = cap;
    }
    memcpy(b->d + b->n, p, n);
    b->n += n;
}

static void put_var(buf *b, unsigned v)
{
    uint8_t t[5];
    int n = 0;
    t[n++] = v & 0x7f;
    while (v >>= 7)
        t[n++] = (uint8_t)(0x80 | (v & 0x7f));
    while (n--)
        put(b, &t[n], 1);
}

static uint8_t *mus2mid(const uint8_t *m, size_t n, size_t *outn)
{
    if (n < 16 || memcmp(m, "MUS\x1a", 4))
        return NULL;
    size_t p = rd16(m + 6);
    if (p >= n)
        return NULL;
    buf b = { 0 };
    static const uint8_t head[] = { 'M', 'T', 'h', 'd', 0, 0, 0, 6, 0, 0, 0, 1, 0, 70, 'M', 'T', 'r', 'k', 0, 0, 0, 0,
                                    0, 0xff, 0x51, 3, 0x07, 0xa1, 0x20 };
    put(&b, head, sizeof head);
    static const uint8_t CTRL[10] = { 0, 0, 1, 7, 10, 11, 91, 93, 64, 67 };
    static const uint8_t SYS[15] = { [10] = 120, [11] = 123, [12] = 126, [13] = 127, [14] = 121 };
    int map[16], next = 0;
    uint8_t vol[16];
    for (int i = 0; i < 16; i++)
        map[i] = -1, vol[i] = 127;
    map[15] = 9;
    unsigned delta = 0;
#define NEXT() (p < n ? m[p++] : (ok = 0, 0))
    int ok = 1;
    while (ok && p < n) {
        uint8_t d = m[p++];
        int type = (d >> 4) & 7, ch = d & 15;
        if (type == 6)
            break;
        if (map[ch] < 0) {
            if (next == 9)
                next++;
            map[ch] = next < 16 ? next++ : 15;
        }
        int mc = map[ch];
        uint8_t ev[3];
        int el = 0;
        switch (type) {
        case 0:
            ev[0] = (uint8_t)(0x80 | mc), ev[1] = NEXT() & 0x7f, ev[2] = 0, el = 3;
            break;
        case 1: {
            uint8_t nt = NEXT();
            if (nt & 0x80)
                vol[ch] = NEXT() & 0x7f;
            ev[0] = (uint8_t)(0x90 | mc), ev[1] = nt & 0x7f, ev[2] = vol[ch], el = 3;
            break;
        }
        case 2: {
            unsigned bend = (unsigned)NEXT() << 6;
            ev[0] = (uint8_t)(0xe0 | mc), ev[1] = bend & 0x7f, ev[2] = (bend >> 7) & 0x7f, el = 3;
            break;
        }
        case 3: {
            uint8_t c = NEXT() & 0x7f;
            if (c < 15 && SYS[c])
                ev[0] = (uint8_t)(0xb0 | mc), ev[1] = SYS[c], ev[2] = 0, el = 3;
            break;
        }
        case 4: {
            uint8_t c = NEXT() & 0x7f, v = NEXT() & 0x7f;
            if (c == 0)
                ev[0] = (uint8_t)(0xc0 | mc), ev[1] = v, el = 2;
            else if (c < 10)
                ev[0] = (uint8_t)(0xb0 | mc), ev[1] = CTRL[c], ev[2] = v, el = 3;
            break;
        }
        case 7:
            NEXT();
            break;
        default:
            break;
        }
        if (el && ok) {
            put_var(&b, delta);
            put(&b, ev, (size_t)el);
            delta = 0;
        }
        if (d & 0x80) {
            unsigned t = 0;
            uint8_t c;
            do {
                c = NEXT();
                t = t * 128 + (c & 0x7f);
            } while (ok && (c & 0x80));
            delta += t;
        }
    }
#undef NEXT
    static const uint8_t end[] = { 0xff, 0x2f, 0 };
    put_var(&b, delta);
    put(&b, end, sizeof end);
    if (!b.d || b.n < sizeof head) {
        free(b.d);
        return NULL;
    }
    size_t tl = b.n - 22;
    b.d[18] = (uint8_t)(tl >> 24), b.d[19] = (uint8_t)(tl >> 16), b.d[20] = (uint8_t)(tl >> 8), b.d[21] = (uint8_t)tl;
    *outn = b.n;
    return b.d;
}

/* ---- the player -------------------------------------------------------------------------- */

typedef struct _Mix_Music Mix_Music;
static void *mx;
static int (*xOpenAudio)(int, Uint16, int, int);
static void (*xCloseAudio)(void);
static int (*xQuerySpec)(int *, Uint16 *, int *);
static Mix_Music *(*xLoadMUS)(const char *);
static Mix_Music *(*xLoadMUS_RW)(SDL_RWops *, int);
static void (*xFreeMusic)(Mix_Music *);
static int (*xPlayMusic)(Mix_Music *, int);
static void (*xPauseMusic)(void);
static void (*xResumeMusic)(void);
static int (*xHaltMusic)(void);
static int (*xFadeOutMusic)(int);
static void (*xHookMusicFinished)(void (*)(void));
static void (*xSetPostMix)(void (*)(void *, Uint8 *, int), void *);
static double (*xGetMusicPosition)(Mix_Music *);
static double (*xMusicDuration)(Mix_Music *);
static const char *(*xGetMusicTitle)(const Mix_Music *);
static int (*xSetTimidityCfg)(const char *);
static int (*xVolumeMusic)(int);
static int (*xInit)(int);

#define SYM(v, name) (*(void **)&(v) = dlsym(mx, name))

static int mx_load(void)
{
    if (mx)
        return 1;
    if (!(mx = dlopen("libSDL2_mixer-2.0.so.0", RTLD_NOW | RTLD_LOCAL)))
        return 0;
    int ok = SYM(xOpenAudio, "Mix_OpenAudio") && SYM(xCloseAudio, "Mix_CloseAudio") &&
             SYM(xQuerySpec, "Mix_QuerySpec") && SYM(xLoadMUS, "Mix_LoadMUS") && SYM(xLoadMUS_RW, "Mix_LoadMUS_RW") &&
             SYM(xFreeMusic, "Mix_FreeMusic") && SYM(xPlayMusic, "Mix_PlayMusic") &&
             SYM(xPauseMusic, "Mix_PauseMusic") && SYM(xResumeMusic, "Mix_ResumeMusic") &&
             SYM(xHaltMusic, "Mix_HaltMusic") && SYM(xFadeOutMusic, "Mix_FadeOutMusic") &&
             SYM(xHookMusicFinished, "Mix_HookMusicFinished") && SYM(xSetPostMix, "Mix_SetPostMix");
    /* SDL2_mixer 2.6 and later's: without them no time, no title, the default instruments */
    SYM(xGetMusicPosition, "Mix_GetMusicPosition");
    SYM(xMusicDuration, "Mix_MusicDuration");
    SYM(xGetMusicTitle, "Mix_GetMusicTitle");
    SYM(xSetTimidityCfg, "Mix_SetTimidityCfg");
    SYM(xVolumeMusic, "Mix_VolumeMusic");
    SYM(xInit, "Mix_Init");
    if (!ok) {
        dlclose(mx);
        mx = NULL;
    }
    return ok;
}

/* a stored zip entry, read from its archive as it plays */
typedef struct {
    FILE *f;
    long start;
    Sint64 size, pos;
} range;

static Sint64 rg_size(SDL_RWops *c) { return ((range *)c->hidden.unknown.data1)->size; }

static Sint64 rg_seek(SDL_RWops *c, Sint64 off, int whence)
{
    range *r = c->hidden.unknown.data1;
    Sint64 p = whence == RW_SEEK_SET ? off : whence == RW_SEEK_CUR ? r->pos + off : r->size + off;
    r->pos = p < 0 ? 0 : p > r->size ? r->size : p;
    return r->pos;
}

static size_t rg_read(SDL_RWops *c, void *ptr, size_t size, size_t num)
{
    range *r = c->hidden.unknown.data1;
    if (!size)
        return 0;
    Sint64 left = r->size - r->pos;
    size_t want = size * num;
    if ((Sint64)want > left)
        want = (size_t)left;
    if (!want || fseek(r->f, r->start + (long)r->pos, SEEK_SET) != 0)
        return 0;
    size_t got = fread(ptr, 1, want, r->f);
    r->pos += (Sint64)got;
    return got / size;
}

static size_t rg_write(SDL_RWops *c, const void *p, size_t s, size_t n)
{
    (void)c, (void)p, (void)s, (void)n;
    return 0;
}

static int rg_close(SDL_RWops *c)
{
    range *r = c->hidden.unknown.data1;
    fclose(r->f);
    free(r);
    SDL_FreeRW(c);
    return 0;
}

static SDL_RWops *range_rw(FILE *f, long start, Sint64 size)
{
    SDL_RWops *c = SDL_AllocRW();
    range *r = malloc(sizeof *r);
    if (!c || !r) {
        if (c)
            SDL_FreeRW(c);
        free(r);
        fclose(f);
        return NULL;
    }
    r->f = f, r->start = start, r->size = size, r->pos = 0;
    c->size = rg_size, c->seek = rg_seek, c->read = rg_read, c->write = rg_write, c->close = rg_close;
    c->type = SDL_RWOPS_UNKNOWN;
    c->hidden.unknown.data1 = r;
    return c;
}

/* ---- Heretic's and Hexen's music through their engine's OPL player -----------------------------
 * oplmus (ports/hexen/oplmus.c) renders the song as 48 kHz 16-bit stereo on its stdout. The mixer
 * reads it as a WAV of the song's length: a header made here, then the pipe. The mixer reads the
 * first bytes to tell the kind and starts again, and its WAV reader steps over the data chunk to look
 * for more chunks and back to its start: the stream knows what came (got) and where the reader thinks
 * it is (pos); the header is there to read again, past what came a read finds nothing, as at a
 * file's end, and back at it the reading goes on. */

/* a MUS song's length in milliseconds as the engine's player times it: each event's wait in whole
 * milliseconds, 500 to 70 ticks (oplplayer.c's ScheduleTrack on mus2mid's MIDI) */
static unsigned mus_ms(const uint8_t *m, size_t n)
{
    if (n < 16 || memcmp(m, "MUS\x1a", 4))
        return 0;
    size_t p = rd16(m + 6);
    unsigned ms = 0, delta = 0;
    while (p < n) {
        uint8_t d = m[p++];
        int type = (d >> 4) & 7;
        if (type == 6)
            break;
        static const int DATA[8] = { 1, 1, 1, 1, 2, 0, 0, 1 };
        int k = DATA[type];
        if (type == 1 && p < n && (m[p] & 0x80))
            k = 2;
        p += (size_t)k;
        if (type != 5 && type != 7) {   /* an event of the MIDI: its wait counted */
            ms += delta * 500 / 70;
            delta = 0;
        }
        if (d & 0x80) {
            unsigned t = 0;
            uint8_t c;
            do {
                c = p < n ? m[p++] : 0;
                t = t * 128 + (c & 0x7f);
            } while (c & 0x80);
            delta += t;
        }
    }
    return ms + delta * 500 / 70;
}

typedef struct {
    int fd;
    pid_t pid;
    Sint64 pos, got, size;
    uint8_t head[44];
} oplpipe;

static Sint64 op_size(SDL_RWops *c) { return ((oplpipe *)c->hidden.unknown.data1)->size; }

static Sint64 op_seek(SDL_RWops *c, Sint64 off, int whence)
{
    oplpipe *o = c->hidden.unknown.data1;
    Sint64 p = whence == RW_SEEK_SET ? off : whence == RW_SEEK_CUR ? o->pos + off : o->size + off;
    if (p < 0)
        return -1;
    o->pos = p;
    return p;
}

static size_t op_read(SDL_RWops *c, void *ptr, size_t size, size_t num)
{
    oplpipe *o = c->hidden.unknown.data1;
    if (!size || o->pos >= o->size)
        return 0;
    size_t want = size * num, n = 0;
    if ((Sint64)want > o->size - o->pos)
        want = (size_t)(o->size - o->pos);
    /* the header, as often as asked (the mixer reads its first bytes to tell the kind, then again) */
    while (n < want && o->pos < 44)
        ((uint8_t *)ptr)[n++] = o->head[o->pos++];
    if (o->got < o->pos)
        o->got = o->pos;
    if (o->pos != o->got)
        return n / size;                /* beyond what came: as at a file's end */
    while (n < want && o->fd >= 0) {
        ssize_t r = read(o->fd, (uint8_t *)ptr + n, want - n);
        if (r <= 0) {
            close(o->fd);
            o->fd = -1;
            break;
        }
        n += (size_t)r;
        o->got += r;
    }
    o->pos = o->got;
    return n / size;
}

static int op_close(SDL_RWops *c)
{
    oplpipe *o = c->hidden.unknown.data1;
    if (o->fd >= 0)
        close(o->fd);
    kill(o->pid, SIGKILL);
    waitpid(o->pid, NULL, 0);
    free(o);
    SDL_FreeRW(c);
    return 0;
}

static void put32(uint8_t *p, unsigned v) { p[0] = (uint8_t)v, p[1] = (uint8_t)(v >> 8), p[2] = (uint8_t)(v >> 16), p[3] = (uint8_t)(v >> 24); }

/* a program's sound as a WAV (16-bit stereo at rate, data bytes of it), its stdout read as the mixer
 * asks; NULL when it does not start */
static SDL_RWops *spawn_rw(char *const argv[], unsigned rate, unsigned data)
{
    int pfd[2];
    if (pipe(pfd) != 0)
        return NULL;
    fcntl(pfd[0], F_SETFD, FD_CLOEXEC);
    fcntl(pfd[0], F_SETPIPE_SZ, 1 << 20);   /* five seconds ahead of the mixer */
    posix_spawn_file_actions_t fa;
    posix_spawn_file_actions_init(&fa);
    posix_spawn_file_actions_adddup2(&fa, pfd[1], 1);
    posix_spawn_file_actions_addclose(&fa, pfd[1]);
    /* its SIGPIPE as the default: it ends when the reader has gone */
    posix_spawnattr_t at;
    sigset_t def;
    posix_spawnattr_init(&at);
    sigemptyset(&def);
    sigaddset(&def, SIGPIPE);
    posix_spawnattr_setsigdefault(&at, &def);
    posix_spawnattr_setflags(&at, POSIX_SPAWN_SETSIGDEF);
    pid_t pid;
    int r = posix_spawn(&pid, argv[0], &fa, &at, argv, NULL);
    posix_spawn_file_actions_destroy(&fa);
    posix_spawnattr_destroy(&at);
    close(pfd[1]);
    SDL_RWops *c = r == 0 ? SDL_AllocRW() : NULL;
    oplpipe *o = c ? calloc(1, sizeof *o) : NULL;
    if (!o) {
        close(pfd[0]);
        if (r == 0) {
            kill(pid, SIGKILL);
            waitpid(pid, NULL, 0);
        }
        if (c)
            SDL_FreeRW(c);
        return NULL;
    }
    static const uint8_t HEAD[44] = { 'R', 'I', 'F', 'F', 0, 0, 0, 0, 'W', 'A', 'V', 'E', 'f', 'm', 't', ' ', 16, 0, 0, 0,
                                      1, 0, 2, 0, 0, 0, 0, 0, 0, 0, 0, 0, 4, 0, 16, 0, 'd', 'a', 't', 'a', 0, 0, 0, 0 };
    memcpy(o->head, HEAD, 44);   /* PCM, two channels, rate a second, 4 bytes a frame, 16 bits */
    put32(o->head + 4, 36 + data);
    put32(o->head + 24, rate);
    put32(o->head + 28, rate * 4);
    put32(o->head + 40, data);
    o->fd = pfd[0], o->pid = pid, o->size = 44 + (Sint64)data;
    c->size = op_size, c->seek = op_seek, c->read = op_read, c->write = rg_write, c->close = op_close;
    c->type = SDL_RWOPS_UNKNOWN;
    c->hidden.unknown.data1 = o;
    return c;
}

/* the song (a MUS lump of the WAD at t->path) through oplmus at 48000 Hz, NULL when it does not start */
static SDL_RWops *opl_rw(const mtrack *t, unsigned ms)
{
    char off[24], len[24];
    snprintf(off, sizeof off, "%lu", t->off);
    snprintf(len, sizeof len, "%u", t->len);
    char *argv[] = { opl_exe, (char *)t->path, off, len, "200", NULL };
    /* the song, the second oplmus adds for the last notes, and a little more: its end comes first */
    return spawn_rw(argv, 48000, (unsigned)(((unsigned long long)ms * 48 + 48000 + 2048) * 4));
}

/* Ikaruga's or Under Defeat's piece through its port's music program at 44100 Hz (scan_ika): as long as its
 * list says, or less if it ends first */
static SDL_RWops *aica_rw(const mtrack *t)
{
    char exe[700], num[24], ms[24], fade[24];
    ika_exe(t->path, exe, sizeof exe);
    snprintf(num, sizeof num, "%lu", t->off);
    snprintf(ms, sizeof ms, "%u", t->len);
    snprintf(fade, sizeof fade, "%u", t->ulen);
    char *argv[] = { exe, (char *)t->path, num, ms, fade, NULL };
    return spawn_rw(argv, 44100, (unsigned)((unsigned long long)t->len * 44100 / 1000 * 4));
}

/* Tyrian's song through its port's tyrian-music at 48000 Hz (music_set_tyrian), Homeworld's piece through
 * its port's homeworld-music at 22050 Hz (music_set_homeworld): as long as its list says */
static SDL_RWops *tyr_rw(const mtrack *t)
{
    char *exe = t->tyr == 2 ? hw_exe : tyr_exe;
    unsigned rate = t->tyr == 2 ? 22050 : 48000;
    char num[24], ms[24], fade[24];
    snprintf(num, sizeof num, "%lu", t->off);
    snprintf(ms, sizeof ms, "%u", t->len);
    snprintf(fade, sizeof fade, "%u", t->ulen);
    char *argv[] = { exe, (char *)t->path, num, ms, fade, NULL };
    return exe[0] ? spawn_rw(argv, rate, (unsigned)((unsigned long long)t->len * rate / 1000 * 4)) : NULL;
}

/* an ADX track (gibletto's ports, 0.21.0) as a WAV of 16-bit stereo at its rate, decoded as the
 * mixer reads it: the whole once, a looped one to its loop's end, its loop once more and 8 s more
 * of it fading out, as game music is played on its own. The mixer seeks back to the data's start
 * after its look at the header: decoding starts over from the first block then, a seek forward
 * decodes up to it */
#define ADX_FADE_S 8
typedef struct {
    gd *g;                              /* the source: a disc's file, or a file of its own */
    gd_file f;
    FILE *fp;
    unsigned long base;                 /* where it starts in its file (an AFS archive's entry) */
    unsigned data, ch, rate, total, lbeg, lend;
    int loop, c1, c2;
    int hist[2][2];
    uint64_t frames, fade;              /* the WAV's frames, the first of the fade */
    uint64_t oframe;                    /* the next frame the decoder makes */
    int16_t blk[64];                    /* the block decoded last, its frames interleaved (stereo) */
    long long blkno;                    /* its number, -1 none */
    Sint64 pos, size;
    uint8_t head[44];
} adxs;

static size_t adx_src(adxs *a, uint64_t off, void *buf, size_t n)
{
    if (a->g)
        return gd_read(a->g, &a->f, off, buf, n);
    return fseeko(a->fp, (off_t)(a->base + off), SEEK_SET) == 0 ? fread(buf, 1, n, a->fp) : 0;
}

/* block B into blk, the prediction going on from the block before (a loop's jump back too, as
 * CRI's player does) */
static void adx_block(adxs *a, uint32_t b)
{
    uint8_t in[36] = { 0 };
    adx_src(a, a->data + (uint64_t)b * 18 * a->ch, in, 18 * a->ch);
    for (unsigned c = 0; c < a->ch; c++) {
        const uint8_t *p = in + 18 * c;
        int scale = (int)be16(p), s1 = a->hist[c][0], s2 = a->hist[c][1];
        for (int k = 0; k < 32; k++) {
            int d = k & 1 ? p[2 + k / 2] & 15 : p[2 + k / 2] >> 4;
            if (d & 8)
                d -= 16;
            int s0 = scale & 0x8000 ? 0 : d * scale + ((a->c1 * s1 + a->c2 * s2) >> 12);
            s0 = s0 > 32767 ? 32767 : s0 < -32768 ? -32768 : s0;
            s2 = s1, s1 = s0;
            a->blk[2 * k + c] = (int16_t)s0;
        }
        a->hist[c][0] = s1, a->hist[c][1] = s2;
    }
    if (a->ch == 1)
        for (int k = 0; k < 32; k++)
            a->blk[2 * k + 1] = a->blk[2 * k];
    a->blkno = b;
}

/* the frame oframe into OUT (two samples), the decoder on to the next */
static void adx_frame(adxs *a, int16_t *out)
{
    uint64_t o = a->oframe++;
    uint32_t s = (uint32_t)o;
    if (a->loop && o >= a->lend)
        s = a->lbeg + (uint32_t)((o - a->lend) % (a->lend - a->lbeg));
    uint32_t b = s / 32;
    if ((long long)b != a->blkno)
        adx_block(a, b);
    int g = 256;
    if (o >= a->fade)
        g = (int)(256 - (o - a->fade) * 256 / ((uint64_t)ADX_FADE_S * a->rate));
    out[0] = (int16_t)(a->blk[2 * (s % 32)] * g / 256);
    out[1] = (int16_t)(a->blk[2 * (s % 32) + 1] * g / 256);
}

static Sint64 ad_size(SDL_RWops *c) { return ((adxs *)c->hidden.unknown.data1)->size; }

static Sint64 ad_seek(SDL_RWops *c, Sint64 off, int whence)
{
    adxs *a = c->hidden.unknown.data1;
    Sint64 p = whence == RW_SEEK_SET ? off : whence == RW_SEEK_CUR ? a->pos + off : a->size + off;
    if (p < 0)
        return -1;
    a->pos = p > a->size ? a->size : p;
    return a->pos;
}

static size_t ad_read(SDL_RWops *c, void *ptr, size_t size, size_t num)
{
    adxs *a = c->hidden.unknown.data1;
    if (!size || a->pos >= a->size)
        return 0;
    size_t want = size * num, n = 0;
    if ((Sint64)want > a->size - a->pos)
        want = (size_t)(a->size - a->pos);
    uint8_t *out = ptr;
    while (n < want && a->pos < 44)
        out[n++] = a->head[a->pos++];
    while (n < want) {
        uint64_t fr = (uint64_t)(a->pos - 44) / 4;
        if (fr < a->oframe) {           /* back: the decoder from the start */
            a->oframe = 0, a->blkno = -1;
            memset(a->hist, 0, sizeof a->hist);
        }
        int16_t s[2];
        while (a->oframe < fr)
            adx_frame(a, s);
        adx_frame(a, s);
        unsigned k = (unsigned)((a->pos - 44) % 4);
        while (k < 4 && n < want) {
            out[n++] = ((const uint8_t *)s)[k++];
            a->pos++;
        }
    }
    return n / size;
}

static void adx_drop(adxs *a);
static int ad_close(SDL_RWops *c)
{
    adx_drop(c->hidden.unknown.data1);
    SDL_FreeRW(c);
    return 0;
}

static void adx_drop(adxs *a)
{
    if (a->fp)
        fclose(a->fp);
    gd_close(a->g);
    free(a);
}

static SDL_RWops *adx_rw(const mtrack *t)
{
    adxs *a = calloc(1, sizeof *a);
    if (!a)
        return NULL;
    a->blkno = -1;
    int ok = 0;
    if (t->kind == MT_GD) {
        a->g = gd_open(t->path);
        a->f.lba = (uint32_t)t->off, a->f.size = t->len;
        ok = a->g != NULL;
    } else {
        ok = (a->fp = fopen(t->path, "rb")) != NULL;
        a->base = t->kind == MT_RANGE ? t->off : 0;
    }
    uint8_t h[0x40] = { 0 };
    if (ok)
        ok = adx_src(a, 0, h, sizeof h) >= 0x14;
    unsigned hoff = be16(h + 2), ver = h[0x12];
    a->ch = h[7], a->rate = be32(h + 8), a->total = be32(h + 12);
    a->data = hoff + 4;
    if (!ok || h[0] != 0x80 || (a->ch != 1 && a->ch != 2) || a->rate < 8000 || a->rate > 96000 || !a->total) {
        adx_drop(a);
        return NULL;
    }
    /* the loop: in version 3's header from 0x18 (enabled, first, at, end), version 4's from 0x28 */
    unsigned lo = ver == 4 ? 0x28 : 0x18;
    if ((ver == 3 || ver == 4) && a->data >= lo + 16 && be32(h + lo)) {
        a->lbeg = be32(h + lo + 4), a->lend = be32(h + lo + 12);
        a->loop = a->lend > a->lbeg && a->lend <= a->total && a->lend - a->lbeg >= a->rate;
    }
    double ca = M_SQRT2 - cos(2.0 * M_PI * be16(h + 16) / a->rate), cb = M_SQRT2 - 1.0;
    double cc = (ca - sqrt((ca + cb) * (ca - cb))) / cb;
    a->c1 = (int)lrint(cc * 2.0 * 4096), a->c2 = (int)lrint(-(cc * cc) * 4096);
    a->frames = a->loop ? (uint64_t)a->lend + (a->lend - a->lbeg) + (uint64_t)ADX_FADE_S * a->rate : a->total;
    a->fade = a->loop ? a->frames - (uint64_t)ADX_FADE_S * a->rate : UINT64_MAX;
    if (a->frames * 4 > 0x7FFF0000u) {
        adx_drop(a);
        return NULL;
    }
    unsigned data = (unsigned)(a->frames * 4);
    static const uint8_t HEAD[44] = { 'R', 'I', 'F', 'F', 0, 0, 0, 0, 'W', 'A', 'V', 'E', 'f', 'm', 't', ' ', 16, 0, 0, 0,
                                      1, 0, 2, 0, 0, 0, 0, 0, 0, 0, 0, 0, 4, 0, 16, 0, 'd', 'a', 't', 'a', 0, 0, 0, 0 };
    memcpy(a->head, HEAD, 44);
    put32(a->head + 4, 36 + data);
    put32(a->head + 24, a->rate);
    put32(a->head + 28, a->rate * 4);
    put32(a->head + 40, data);
    a->size = 44 + (Sint64)data;
    SDL_RWops *c = SDL_AllocRW();
    if (!c) {
        adx_drop(a);
        return NULL;
    }
    c->size = ad_size, c->seek = ad_seek, c->read = ad_read, c->write = rg_write, c->close = ad_close;
    c->type = SDL_RWOPS_UNKNOWN;
    c->hidden.unknown.data1 = a;
    return c;
}

/* ---- music made as the mixer reads it ---------------------------------------------------------
 * A WAV of 16-bit stereo whose frames a maker gives in order (Touhou 7's sound with its loop, Cave Story's
 * songs), GEN_BLK at a time. As an ADX track's: the mixer seeks back to the data's start after its look at the
 * header, and the maker starts over then; a seek forward makes the frames up to it. The last frames from
 * fade on fade out. */
#define GEN_BLK 1024
typedef struct {
    void *ctx;
    void (*reset)(void *ctx);
    void (*make)(void *ctx, int16_t *out, int frames);
    void (*drop)(void *ctx);
    uint64_t frames, fade;              /* all of them, the first of the fade (UINT64_MAX none) */
    uint64_t oframe;                    /* the next the maker gives */
    int16_t blk[2 * GEN_BLK];           /* the block made last, */
    uint64_t blk0;                      /* its first frame */
    int blkn;                           /* and how many it holds, 0 none */
    Sint64 pos, size;
    uint8_t head[44];
} gens;

static Sint64 gn_size(SDL_RWops *c) { return ((gens *)c->hidden.unknown.data1)->size; }

static Sint64 gn_seek(SDL_RWops *c, Sint64 off, int whence)
{
    gens *g = c->hidden.unknown.data1;
    Sint64 p = whence == RW_SEEK_SET ? off : whence == RW_SEEK_CUR ? g->pos + off : g->size + off;
    g->pos = p < 0 ? 0 : p > g->size ? g->size : p;
    return g->pos;
}

static size_t gn_read(SDL_RWops *c, void *ptr, size_t size, size_t num)
{
    gens *g = c->hidden.unknown.data1;
    if (!size)
        return 0;
    size_t want = size * num, done = 0;
    if ((Sint64)want > g->size - g->pos)
        want = (size_t)(g->size - g->pos);
    while (done < want) {
        if (g->pos < 44) {
            size_t k = (size_t)(44 - g->pos) < want - done ? (size_t)(44 - g->pos) : want - done;
            memcpy((uint8_t *)ptr + done, g->head + g->pos, k);
            g->pos += (Sint64)k, done += k;
            continue;
        }
        uint64_t b = (uint64_t)g->pos - 44, fr = b / 4;
        if (!g->blkn || fr < g->blk0 || fr >= g->blk0 + (uint64_t)g->blkn) {
            if (fr < g->oframe) {
                g->reset(g->ctx);
                g->oframe = 0;
            }
            do {
                uint64_t left = g->frames - g->oframe;
                int n = left < GEN_BLK ? (int)left : GEN_BLK;
                if (n <= 0)
                    break;
                g->make(g->ctx, g->blk, n);
                for (int i = 0; i < n; i++) {
                    uint64_t at = g->oframe + (uint64_t)i;
                    if (at >= g->fade) {
                        float k = (float)(g->frames - at) / (float)(g->frames - g->fade);
                        g->blk[2 * i] = (int16_t)(g->blk[2 * i] * k), g->blk[2 * i + 1] = (int16_t)(g->blk[2 * i + 1] * k);
                    }
                }
                g->blk0 = g->oframe, g->blkn = n, g->oframe += (uint64_t)n;
            } while (fr >= g->blk0 + (uint64_t)g->blkn);
            if (!g->blkn || fr < g->blk0 || fr >= g->blk0 + (uint64_t)g->blkn)
                break;
        }
        size_t o = (size_t)(b - g->blk0 * 4), k = (size_t)g->blkn * 4 - o;
        if (k > want - done)
            k = want - done;
        memcpy((uint8_t *)ptr + done, (const uint8_t *)g->blk + o, k);
        g->pos += (Sint64)k, done += k;
    }
    return done / size;
}

static int gn_close(SDL_RWops *c)
{
    gens *g = c->hidden.unknown.data1;
    g->drop(g->ctx);
    free(g);
    SDL_FreeRW(c);
    return 0;
}

/* the frames of a maker as a WAV at rate (ctx is the maker's, dropped with the stream or here when there is none) */
static SDL_RWops *gen_rw(void *ctx, void (*reset)(void *), void (*make)(void *, int16_t *, int), void (*drop)(void *),
                         unsigned rate, uint64_t frames, uint64_t fade)
{
    SDL_RWops *c = frames && frames * 4 <= 0x7FFF0000u ? SDL_AllocRW() : NULL;
    gens *g = c ? calloc(1, sizeof *g) : NULL;
    if (!g) {
        if (c)
            SDL_FreeRW(c);
        drop(ctx);
        return NULL;
    }
    g->ctx = ctx, g->reset = reset, g->make = make, g->drop = drop, g->frames = frames, g->fade = fade;
    unsigned data = (unsigned)(frames * 4);
    static const uint8_t HEAD[44] = { 'R', 'I', 'F', 'F', 0, 0, 0, 0, 'W', 'A', 'V', 'E', 'f', 'm', 't', ' ', 16, 0, 0, 0,
                                      1, 0, 2, 0, 0, 0, 0, 0, 0, 0, 0, 0, 4, 0, 16, 0, 'd', 'a', 't', 'a', 0, 0, 0, 0 };
    memcpy(g->head, HEAD, 44);
    put32(g->head + 4, 36 + data);
    put32(g->head + 24, rate);
    put32(g->head + 28, rate * 4);
    put32(g->head + 40, data);
    g->size = 44 + (Sint64)data;
    reset(ctx);
    c->size = gn_size, c->seek = gn_seek, c->read = gn_read, c->write = rg_write, c->close = gn_close;
    c->type = SDL_RWOPS_UNKNOWN;
    c->hidden.unknown.data1 = g;
    return c;
}

/* plain sound in a file (Touhou 7's thbgm.dat, a .pcm file), played as an ADX track is: the whole once, and one
 * with a loop to its end, its loop once more and GEN_FADE_S more of it fading out */
#define GEN_FADE_S 8
typedef struct {
    FILE *f;
    unsigned long start;
    uint64_t total, intro, at;          /* its frames, those before the loop, the next one */
    int loop;
} pcml;

static void pc_reset(void *ctx) { ((pcml *)ctx)->at = 0; }

static void pc_make(void *ctx, int16_t *out, int frames)
{
    pcml *p = ctx;
    while (frames > 0) {
        uint64_t src = p->at, run = p->total > p->at ? p->total - p->at : 0;
        if (p->at >= p->total && p->loop) {
            uint64_t in = (p->at - p->total) % (p->total - p->intro);
            src = p->intro + in, run = p->total - p->intro - in;
        }
        int n = run < (uint64_t)frames ? (int)run : frames;
        size_t got = n > 0 && fseeko(p->f, (off_t)(p->start + src * 4), SEEK_SET) == 0 ? fread(out, 4, (size_t)n, p->f) : 0;
        if (n <= 0 || got < (size_t)n) {        /* past its end, or the file is short: silence */
            memset(out + 2 * got, 0, ((size_t)frames - got) * 4);
            p->at += (uint64_t)frames;
            return;
        }
        out += 2 * n, frames -= n, p->at += (uint64_t)n;
    }
}

static void pc_drop(void *ctx)
{
    pcml *p = ctx;
    if (p->f)
        fclose(p->f);
    free(p);
}

static SDL_RWops *pcm_rw(const mtrack *t)
{
    pcml *p = calloc(1, sizeof *p);
    if (!p || !(p->f = fopen(t->path, "rb"))) {
        free(p);
        return NULL;
    }
    p->start = t->off, p->total = t->len / 4, p->intro = t->ulen / 4;
    unsigned rate = t->pcm;
    p->loop = p->intro < p->total && p->total - p->intro >= rate;
    uint64_t frames = p->loop ? p->total + (p->total - p->intro) + GEN_FADE_S * rate : p->total;
    return gen_rw(p, pc_reset, pc_make, pc_drop, rate, frames, p->loop ? frames - GEN_FADE_S * rate : UINT64_MAX);
}

/* Cave Story's song (organya.h), played the same way: with its loop once more and a fade */
static void og_reset(void *ctx) { org_reset(ctx); }
static void og_make(void *ctx, int16_t *out, int frames) { org_make(ctx, out, frames); }
static void og_drop(void *ctx) { org_free(ctx); }

static SDL_RWops *org_rw(const mtrack *t)
{
    org_song *s = org_load(t->path);
    if (!s)
        return NULL;
    uint64_t frames = org_frames(s, GEN_FADE_S * ORG_RATE);
    return gen_rw(s, og_reset, og_make, og_drop, ORG_RATE, frames,
                  s->loops ? frames - (uint64_t)GEN_FADE_S * ORG_RATE : UINT64_MAX);
}

/* the track opened for playing; *mem the bytes it plays from, freed after it (NULL: its file) */
static Mix_Music *open_track(const mtrack *t, void **mem, char *err, size_t en)
{
    *mem = NULL;
    if (t->org || t->pcm) {
        SDL_RWops *rw = t->org ? org_rw(t) : pcm_rw(t);
        Mix_Music *m = rw ? xLoadMUS_RW(rw, 1) : NULL;
        if (!m)
            snprintf(err, en, "%s", rw ? SDL_GetError() : "Couldn't read the music");
        return m;
    }
    if (t->aica) {
        SDL_RWops *rw = aica_rw(t);
        Mix_Music *m = rw ? xLoadMUS_RW(rw, 1) : NULL;
        if (!m)
            snprintf(err, en, "%s", rw ? SDL_GetError() : "Couldn't start the game's music player");
        return m;
    }
    if (t->tyr) {
        SDL_RWops *rw = tyr_rw(t);
        Mix_Music *m = rw ? xLoadMUS_RW(rw, 1) : NULL;
        if (!m)
            snprintf(err, en, "%s", rw ? SDL_GetError() : t->tyr == 2 ? "Couldn't start Homeworld's music player"
                                                                         : "Couldn't start Tyrian's music player");
        return m;
    }
    if (t->adx) {
        SDL_RWops *rw = adx_rw(t);
        Mix_Music *m = rw ? xLoadMUS_RW(rw, 1) : NULL;
        if (!m)
            snprintf(err, en, "%s", rw ? SDL_GetError() : "Couldn't read the ADX music");
        return m;
    }
    if (t->kind == MT_FILE) {
        Mix_Music *m = xLoadMUS(t->path);
        if (!m)
            snprintf(err, en, "%s", SDL_GetError());
        return m;
    }
    FILE *f = fopen(t->path, "rb");
    if (!f) {
        snprintf(err, en, "Can't open %s", t->path);
        return NULL;
    }
    uint8_t *d = NULL;
    size_t n = 0;
    if (t->kind == MT_RANGE) {
        d = read_at(f, t->off, t->len);
        n = t->len;
        fclose(f);
        if (t->rff && d)
            rff_crypt(d, n < 256 ? n : 256, 0);
        unsigned ms = t->opl && opl_exe[0] && d ? mus_ms(d, n) : 0;
        if (ms) {
            free(d);
            SDL_RWops *rw = opl_rw(t, ms);
            Mix_Music *m = rw ? xLoadMUS_RW(rw, 1) : NULL;
            if (!m)
                snprintf(err, en, "%s", rw ? SDL_GetError() : "Couldn't start the OPL player");
            return m;
        }
        if (d && n >= 4 && !memcmp(d, "MUS\x1a", 4)) {
            uint8_t *mid = mus2mid(d, n, &n);
            free(d);
            d = mid;
        }
        if (d && n >= 4 && !memcmp(d, "RSRC", 4)) {     /* Godot 4's Ogg Vorbis: an Ogg file again (godotpck.h) */
            uint8_t *ogg = gdp_ogg(d, n, &n);
            free(d);
            d = ogg;
        }
    } else {
        uint8_t lh[30];
        if (fseek(f, (long)t->off, SEEK_SET) != 0 || fread(lh, 1, 30, f) != 30 || memcmp(lh, "PK\3\4", 4)) {
            fclose(f);
            snprintf(err, en, "A damaged archive");
            return NULL;
        }
        long data = (long)t->off + 30 + rd16(lh + 26) + rd16(lh + 28);
        if (t->method == 0) {
            SDL_RWops *rw = range_rw(f, data, t->len);
            Mix_Music *m = rw ? xLoadMUS_RW(rw, 1) : NULL;
            if (!m)
                snprintf(err, en, "%s", SDL_GetError());
            return m;
        }
        uint8_t *c = read_at(f, (unsigned long)data, t->len);
        fclose(f);
        d = c ? malloc(t->ulen ? t->ulen : 1) : NULL;
        if (d && stbi_zlib_decode_noheader_buffer((char *)d, (int)t->ulen, (const char *)c, (int)t->len) != (int)t->ulen) {
            free(d);
            d = NULL;
        }
        free(c);
        n = t->ulen;
    }
    if (!d) {
        snprintf(err, en, "Couldn't read the music");
        return NULL;
    }
    SDL_RWops *rw = SDL_RWFromConstMem(d, (int)n);
    Mix_Music *m = rw ? xLoadMUS_RW(rw, 1) : NULL;
    if (!m) {
        snprintf(err, en, "%s", SDL_GetError());
        free(d);
        return NULL;
    }
    *mem = d;
    return m;
}

#define SCOPE 4096
static _Atomic float scope[SCOPE];
static _Atomic unsigned scope_w;
/* the same frames as 16-bit stereo, a word each (left in the low half), for the visualizer */
static _Atomic uint32_t stereo[SCOPE];
static int dev_ch = 2;
static Uint16 dev_fmt;

static void on_mix(void *u, Uint8 *stream, int len)
{
    (void)u;
    if (dev_fmt != AUDIO_S16SYS || dev_ch < 1)
        return;
    const Sint16 *s = (const Sint16 *)stream;
    int frames = len / 2 / dev_ch, nc = dev_ch < 2 ? dev_ch : 2;
    unsigned w = atomic_load_explicit(&scope_w, memory_order_relaxed);
    for (int i = 0; i < frames; i++) {
        float v = 0;
        for (int c = 0; c < nc; c++)
            v += s[i * dev_ch + c];
        uint16_t l = (uint16_t)s[i * dev_ch], r = (uint16_t)s[i * dev_ch + (nc > 1)];
        atomic_store_explicit(&stereo[w & (SCOPE - 1)], l | (uint32_t)r << 16, memory_order_relaxed);
        atomic_store_explicit(&scope[w++ & (SCOPE - 1)], v / (32768.0f * nc), memory_order_relaxed);
    }
    atomic_store_explicit(&scope_w, w, memory_order_release);
}

static _Atomic int fin;                 /* the mixer's word: the music stopped */
static void on_finished(void) { atomic_store(&fin, 1); }

/* the drawing thread's, apart from what the thread fills while it runs (ld_*, dev_*) */
static int st = MS_IDLE, dev_open, fading, ended;
static pthread_t th;
static int th_live;
static _Atomic int th_done;
static mtrack ld_t, pend_t;
static char ld_cfg[600], pend_cfg[600], ld_err[200], err[200], title[128];
/* the instruments the device was opened with: SDL2_mixer's Timidity reads its list when the device
 * opens (Mix_OpenAudio), so a track with another list (EAWPats once downloaded, 0.22.2) opens it again */
static char dev_cfg[600];
static Mix_Music *ld_m, *cur;
static void *ld_mem, *cur_mem;
static int pend, cancel;

/* a title the list can show: UTF-8, and no writing the list's font has no letters for (Touhou 6's WAV files
 * carry their Japanese titles in the encoding of the game's time, which is neither) */
static int showable(const char *t)
{
    const unsigned char *p = (const unsigned char *)t;
    while (*p) {
        unsigned c = *p, n = c < 0x80 ? 0 : (c & 0xE0) == 0xC0 ? 1 : (c & 0xF0) == 0xE0 ? 2 : (c & 0xF8) == 0xF0 ? 3 : 9;
        if (n == 9 || c < 0x20)
            return 0;
        c = n == 0 ? c : n == 1 ? c & 0x1F : n == 2 ? c & 0x0F : c & 0x07;
        for (p++; n; n--, p++) {
            if ((*p & 0xC0) != 0x80)
                return 0;
            c = c << 6 | (*p & 0x3F);
        }
        if (c >= 0x2E80)
            return 0;
    }
    return 1;
}

/* a title that only counts: GOG's "AudioTrack 02", "Track 5" (the list says as much) */
static int numbered(const char *t)
{
    while (*t == ' ')
        t++;
    if (!strncasecmp(t, "audio", 5))
        t += 5;
    while (*t == ' ' || *t == '_')
        t++;
    if (!strncasecmp(t, "track", 5))
        t += 5;
    while (*t == ' ' || *t == '_' || *t == '-' || *t == '#')
        t++;
    return strspn(t, "0123456789") == strlen(t);
}

static void *loader(void *arg)
{
    (void)arg;
    ld_m = NULL, ld_mem = NULL, ld_err[0] = 0;
    if (!dev_open) {
        if (!mx_load()) {
            snprintf(ld_err, sizeof ld_err, "No sound library (SDL2_mixer)");
            goto out;
        }
        if (SDL_InitSubSystem(SDL_INIT_AUDIO) != 0) {
            snprintf(ld_err, sizeof ld_err, "No sound device: %s", SDL_GetError());
            goto out;
        }
        if (xSetTimidityCfg && ld_cfg[0])
            xSetTimidityCfg(ld_cfg);
        snprintf(dev_cfg, sizeof dev_cfg, "%s", ld_cfg);
        if (xInit)
            xInit(0x08 | 0x10 | 0x20);  /* MIX_INIT_MP3, _OGG, _MID */
        /* 48 kHz, the core's rate (the games' too) */
        if (xOpenAudio(48000, AUDIO_S16SYS, 2, 2048) != 0) {
            snprintf(ld_err, sizeof ld_err, "No sound device: %s", SDL_GetError());
            SDL_QuitSubSystem(SDL_INIT_AUDIO);
            goto out;
        }
        int fr = 0, ch = 0;
        Uint16 fmt = 0;
        xQuerySpec(&fr, &fmt, &ch);
        dev_ch = ch > 0 ? ch : 2, dev_fmt = fmt;
        xHookMusicFinished(on_finished);
        xSetPostMix(on_mix, NULL);
        dev_open = 1;
    }
    ld_m = open_track(&ld_t, &ld_mem, ld_err, sizeof ld_err);
out:
    atomic_store(&th_done, 1);
    return NULL;
}

static void spawn(void)
{
    atomic_store(&th_done, 0);
    if (pthread_create(&th, NULL, loader, NULL) == 0)
        th_live = 1, st = MS_LOADING;
    else
        snprintf(err, sizeof err, "Couldn't start reading"), st = MS_FAILED;
}

static void drop_loaded(void)
{
    if (ld_m)
        xFreeMusic(ld_m);
    free(ld_mem);
    ld_m = NULL, ld_mem = NULL;
}

static void halt_cur(void)
{
    if (!cur)
        return;
    xHaltMusic();
    xFreeMusic(cur);
    free(cur_mem);
    cur = NULL, cur_mem = NULL;
    atomic_store(&fin, 0);
    title[0] = 0;
}

static void close_dev(void)
{
    if (!dev_open)
        return;
    xCloseAudio();
    SDL_QuitSubSystem(SDL_INIT_AUDIO);
    dev_open = 0;
    atomic_store(&scope_w, 0);
    for (int i = 0; i < SCOPE; i++) {
        atomic_store_explicit(&scope[i], 0, memory_order_relaxed);
        atomic_store_explicit(&stereo[i], 0, memory_order_relaxed);
    }
}

/* the device opened with other instruments than the track's: closed, the loader opens it again */
static void cfg_check(void)
{
    if (dev_open && strcmp(dev_cfg, ld_cfg)) {
        halt_cur();                     /* (a track still on: the postponed start's case) */
        close_dev();
    }
}

void music_start(const mtrack *t, const char *timidity)
{
    err[0] = 0, ended = 0;
    if (th_live) {
        pend = 1, cancel = 0, pend_t = *t;
        snprintf(pend_cfg, sizeof pend_cfg, "%s", timidity ? timidity : "");
        st = MS_LOADING;
        return;
    }
    halt_cur();
    fading = 0;
    ld_t = *t;
    snprintf(ld_cfg, sizeof ld_cfg, "%s", timidity ? timidity : "");
    cfg_check();
    spawn();
}

void music_tick(void)
{
    if (th_live && atomic_load(&th_done)) {
        pthread_join(th, NULL);
        th_live = 0;
        if (cancel || pend) {
            drop_loaded();
            if (pend) {
                pend = 0, cancel = 0, ld_t = pend_t;
                snprintf(ld_cfg, sizeof ld_cfg, "%s", pend_cfg);
                cfg_check();
                spawn();
            } else {
                cancel = 0;
                close_dev();
                st = MS_IDLE;
            }
            return;
        }
        if (!ld_m) {
            snprintf(err, sizeof err, "%s", ld_err[0] ? ld_err : "Couldn't play it");
            st = MS_FAILED;
            return;
        }
        cur = ld_m, cur_mem = ld_mem, ld_m = NULL, ld_mem = NULL;
        const char *tt = xGetMusicTitle ? xGetMusicTitle(cur) : NULL;
        /* (not a title that the list's name already says, whole or as a part of it) */
        snprintf(title, sizeof title, "%s", tt && !numbered(tt) && showable(tt) ? tt : "");
        for (size_t n = strlen(title); n && title[n - 1] == ' '; n--)
            title[n - 1] = 0;
        for (const char *l = ld_t.label; title[0] && *l; l++)
            if (!strncasecmp(l, title, strlen(title))) {
                title[0] = 0;
                break;
            }
        atomic_store(&fin, 0);
        fading = 0;
        /* MIDI through Timidity at half the mixer's volume (0.22.2): at the whole one its loud parts
         * clipped, Duke Nukem 3D's "Grabbag" in 1.4 % of its samples with EAWPats and FreePats alike, at
         * 64 in a few hundred of a song's millions; Ogg, MP3, ADX and the OPL player's as they are */
        if (xVolumeMusic)
            xVolumeMusic(ld_t.midi && !ld_t.opl ? 64 : 128);
        if (xPlayMusic(cur, 1) != 0) {
            snprintf(err, sizeof err, "%s", SDL_GetError());
            xFreeMusic(cur);
            free(cur_mem);
            cur = NULL, cur_mem = NULL;
            st = MS_FAILED;
            return;
        }
        st = MS_PLAYING;
    }
    if (cur && atomic_exchange(&fin, 0)) {
        xFreeMusic(cur);
        free(cur_mem);
        cur = NULL, cur_mem = NULL, title[0] = 0;
        ended = !fading;
        fading = 0;
        st = MS_IDLE;
    }
}

int music_state(void) { return st; }

int music_ended(void)
{
    int e = ended;
    ended = 0;
    return e;
}

const char *music_error(void) { return err; }

void music_pause(int on)
{
    if (on && st == MS_PLAYING && cur)
        xPauseMusic(), st = MS_PAUSED;
    else if (!on && st == MS_PAUSED && cur)
        xResumeMusic(), st = MS_PLAYING;
}

void music_stop(void)
{
    ended = 0;
    if (th_live) {
        pend = 0, cancel = 1;           /* music_tick closes it when the thread is done */
        st = MS_IDLE;
        return;
    }
    halt_cur();
    close_dev();
    st = MS_IDLE;
}

void music_fade(int ms)
{
    if (th_live)
        pend = 0, cancel = 1;
    if (!cur)
        return;
    fading = 1;
    if (st == MS_PAUSED)
        halt_cur(), st = MS_IDLE;
    else
        xFadeOutMusic(ms);
}

double music_pos(void) { return cur && xGetMusicPosition ? xGetMusicPosition(cur) : -1; }
double music_len(void) { return cur && xMusicDuration ? xMusicDuration(cur) : -1; }
const char *music_title(void) { return title; }

void music_scope(float *out, int n)
{
    if (n > 1024)
        n = 1024;
    unsigned w = atomic_load_explicit(&scope_w, memory_order_acquire);
    for (int i = 0; i < n; i++)
        out[i] = atomic_load_explicit(&scope[(w - (unsigned)n + (unsigned)i) & (SCOPE - 1)], memory_order_relaxed);
}

void music_pcm(short *out, int n)
{
    if (n > 2048)
        n = 2048;
    unsigned w = atomic_load_explicit(&scope_w, memory_order_acquire);
    for (int i = 0; i < n; i++) {
        uint32_t v = atomic_load_explicit(&stereo[(w - (unsigned)n + (unsigned)i) & (SCOPE - 1)], memory_order_relaxed);
        out[2 * i] = (short)(v & 0xffff), out[2 * i + 1] = (short)(v >> 16);
    }
}

void music_quit(void)
{
    if (th_live) {
        pthread_join(th, NULL);
        th_live = 0;
        drop_loaded();
    }
    pend = 0, cancel = 0;
    halt_cur();
    close_dev();
    st = MS_IDLE;
}
