/* Tomb Raider I PlayStation CD media for the PC OpenLara campaign. */
#define _FILE_OFFSET_BITS 64
#include "tr1psx.h"

#include <ctype.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <sys/stat.h>

#ifndef _WIN32
#include <strings.h>
#else
#define strcasecmp _stricmp
#define fseeko _fseeki64
#define stat _stat64
#define lstat _stat64
#endif

enum { SECTOR = 2352, CHD_FRAME = 2448, PAYLOAD = 2048, MAX_TRACKS = 99 };
typedef struct {
    int file, start, end, audio;
} track;

static uint32_t read32(const unsigned char *p)
{
    return p[0] | (uint32_t)p[1] << 8 | (uint32_t)p[2] << 16 | (uint32_t)p[3] << 24;
}

static void write32(unsigned char *p, uint32_t v)
{
    for (int i = 0; i < 4; i++)
        p[i] = (unsigned char)(v >> (8 * i));
}

static int disc_path(char *out, size_t size, const char *cue, const char *name)
{
    const char *slash = strrchr(cue, '/');
    int n = slash ? snprintf(out, size, "%.*s/%s", (int)(slash - cue), cue, name)
                  : snprintf(out, size, "%s", name);
    return n >= 0 && (size_t)n < size;
}

static int bin_name(const char *name)
{
    size_t n = strlen(name);
    return n > 4 && !strpbrk(name, "/\\:") && !strcasecmp(name + n - 4, ".bin");
}

/* The verified SLUS-00152 release has one MODE2 data track and audio tracks 02–57.
 * Support both packed and per-track BIN files within the cue's directory. */
static int read_cue(const char *cue, tr1psx_files *files, track *tracks)
{
    FILE *sheet = fopen(cue, "rb");
    if (!sheet)
        return 0;
    char line[768];
    int count = 0, ok = 1, lengths[MAX_TRACKS];
    while (ok && fgets(line, sizeof line, sheet)) {
        const char *s = line;
        while (isspace((unsigned char)*s))
            s++;
        if (!strncmp(s, "FILE ", 5)) {
            char name[256], type[16], path[TR1PSX_PATH];
            struct stat st;
            if (files->count == MAX_TRACKS ||
                (sscanf(s, "FILE \"%255[^\"]\" %15s", name, type) != 2 &&
                 sscanf(s, "FILE %255s %15s", name, type) != 2) ||
                strcmp(type, "BINARY") || !bin_name(name) ||
                !disc_path(path, sizeof path, cue, name) || lstat(path, &st) ||
                !S_ISREG(st.st_mode) || st.st_size <= 0 || st.st_size % SECTOR ||
                st.st_size / SECTOR > 360000) {
                ok = 0;
                break;
            }
            strcpy(files->name[files->count], name);
            lengths[files->count++] = (int)(st.st_size / SECTOR);
        } else if (!strncmp(s, "TRACK ", 6)) {
            int id;
            char type[32];
            if (!files->count || count == MAX_TRACKS ||
                sscanf(s, "TRACK %d %31s", &id, type) != 2 || id != count + 1 ||
                strcmp(type, count ? "AUDIO" : "MODE2/2352")) {
                ok = 0;
                break;
            }
            tracks[count] = (track){ files->count - 1, -1, -1, count != 0 };
            count++;
        } else if (!strncmp(s, "INDEX 01 ", 9) || !strncmp(s, "INDEX 00 ", 9)) {
            int m, sec, frame;
            if (!count || sscanf(s + 9, "%d:%d:%d", &m, &sec, &frame) != 3 ||
                m < 0 || m > 80 || sec < 0 || sec >= 60 || frame < 0 || frame >= 75) {
                ok = 0;
                break;
            }
            int sector = 75 * (60 * m + sec) + frame;
            if (s[7] == '1')
                tracks[count - 1].start = sector;
            if (count > 1 && tracks[count - 2].file == tracks[count - 1].file &&
                tracks[count - 2].end < 0)
                tracks[count - 2].end = sector;
        }
    }
    ok = ok && !ferror(sheet) && count == 57;
    fclose(sheet);
    for (int i = 0; ok && i < count; i++) {
        track *t = &tracks[i];
        if (t->end < 0)
            t->end = lengths[t->file];
        ok = t->start >= 0 && t->end > t->start && t->end <= lengths[t->file];
    }
    for (int i = 0; ok && i < files->count; i++) {
        int used = 0;
        for (int j = 0; j < count; j++)
            used |= tracks[j].file == i;
        ok = used;
    }
    return ok;
}

typedef struct {
    FILE *fp;
    uint32_t base, sectors, stride;
} data_track;

static int sector_at(data_track *t, uint32_t lba, unsigned char *out)
{
    return lba < t->sectors && !fseeko(t->fp, (int64_t)(t->base + lba) * t->stride, SEEK_SET) &&
           fread(out, 1, SECTOR, t->fp) == SECTOR;
}

typedef struct {
    uint32_t lba, size;
    int dir;
    char name[32];
} entry;

typedef int (*entry_fn)(data_track *, const entry *, void *);

static int walk(data_track *t, const entry *dir, entry_fn fn, void *arg)
{
    if (!dir->dir || dir->size == 0 || dir->size > 1048576)
        return 0;
    unsigned char buf[SECTOR];
    for (uint32_t at = 0; at < dir->size; at += PAYLOAD) {
        if (!sector_at(t, dir->lba + at / PAYLOAD, buf))
            return 0;
        const unsigned char *data = buf + 24;
        unsigned limit = dir->size - at < PAYLOAD ? dir->size - at : PAYLOAD;
        for (unsigned pos = 0; pos < limit && data[pos]; pos += data[pos]) {
            const unsigned char *r = data + pos;
            if (r[0] < 34 || r[0] > limit - pos || r[32] > r[0] - 33)
                return 0;
            if (r[32] == 1 && r[33] <= 1)
                continue;
            if (!r[32] || r[32] >= sizeof ((entry *)0)->name)
                continue;
            entry e = { read32(r + 2), read32(r + 10), (r[25] & 2) != 0, {0} };
            memcpy(e.name, r + 33, r[32]);
            char *version = strchr(e.name, ';');
            if (version)
                *version = 0;
            for (char *c = e.name; *c; c++) {
                *c = (char)toupper((unsigned char)*c);
                if (!isalnum((unsigned char)*c) && !strchr("_.", *c))
                    return 0;
            }
            if (!fn(t, &e, arg))
                return 0;
        }
    }
    return 1;
}

typedef struct {
    const char *out;
    entry fmv, deldata;
    int usa, executable, movies;
    void (*report)(const char *name);
} media;

static int catalogue(data_track *t, const entry *e, void *arg)
{
    media *m = arg;
    if (e->dir && !strcmp(e->name, "FMV"))
        m->fmv = *e;
    else if (e->dir && !strcmp(e->name, "DELDATA"))
        m->deldata = *e;
    else if (!e->dir && !strcmp(e->name, "SLUS_001.52"))
        m->executable = 1;
    else if (!e->dir && !strcmp(e->name, "SYSTEM.CNF") && e->size < PAYLOAD) {
        unsigned char raw[SECTOR];
        if (!sector_at(t, e->lba, raw))
            return 0;
        raw[24 + e->size] = 0;
        for (uint32_t i = 0; i < e->size; i++)
            raw[24 + i] = (unsigned char)toupper(raw[24 + i]);
        m->usa = strstr((char *)raw + 24, "SLUS_001.52") != NULL;
    }
    return 1;
}

static int is_usa_disc(data_track *track, media *m)
{
    unsigned char raw[SECTOR];
    if (!sector_at(track, 16, raw) || raw[15] != 2 || raw[24] != 1 || memcmp(raw + 25, "CD001", 5))
        return 0;
    entry root = { read32(raw + 182), read32(raw + 190), 1, {0} };
    return walk(track, &root, catalogue, m) && m->usa && m->executable && m->fmv.dir && m->deldata.dir;
}

static int open_data_track(const char *cue, const tr1psx_files *files, const track *first, data_track *t)
{
    char path[TR1PSX_PATH];
    if (!disc_path(path, sizeof path, cue, files->name[first->file]))
        return 0;
    *t = (data_track){ fopen(path, "rb"), (uint32_t)first->start,
                       (uint32_t)(first->end - first->start), SECTOR };
    return t->fp != NULL;
}

int tr1psx_is_cue(const char *cue)
{
    tr1psx_files files = {0};
    track tracks[MAX_TRACKS] = {{0}};
    data_track t;
    if (!read_cue(cue, &files, tracks) || !open_data_track(cue, &files, &tracks[0], &t))
        return 0;
    media m = {0};
    int ok = is_usa_disc(&t, &m);
    fclose(t.fp);
    return ok;
}

int tr1psx_is_raw_probe(const char *path)
{
    struct stat st;
    if (stat(path, &st) || st.st_size <= 0 || st.st_size % CHD_FRAME || st.st_size / CHD_FRAME > 1024)
        return 0;
    FILE *fp = fopen(path, "rb");
    if (!fp)
        return 0;
    uint32_t frames = (uint32_t)(st.st_size / CHD_FRAME);
    int ok = 0;
    /* Some CD images keep a first-track pregap in the raw frames. */
    for (uint32_t base = 0; !ok && base <= 150 && base + 16 < frames; base++) {
        data_track t = { fp, base, frames - base, CHD_FRAME };
        media m = {0};
        ok = is_usa_disc(&t, &m);
    }
    fclose(fp);
    return ok;
}

static int extract_file(data_track *t, const entry *e, const char *out, int movie)
{
    uint32_t sectors = e->size / PAYLOAD + (e->size % PAYLOAD != 0);
    if (!sectors || e->lba >= t->sectors || sectors > t->sectors - e->lba)
        return 0;
    char path[TR1PSX_PATH];
    int n = snprintf(path, sizeof path, "%s/%s/%s", out, movie ? "FMV" : "DELDATA", e->name);
    FILE *fp = n < 0 || (size_t)n >= sizeof path ? NULL : fopen(path, "wb");
    if (!fp)
        return 0;
    unsigned char raw[SECTOR];
    int ok = 1;
    uint32_t remaining = e->size;
    for (uint32_t i = 0; ok && i < sectors; i++) {
        size_t count = remaining < PAYLOAD ? remaining : PAYLOAD;
        ok = sector_at(t, e->lba + i, raw);
        if (ok)
            ok = movie ? fwrite(raw, 1, sizeof raw, fp) == sizeof raw
                       : fwrite(raw + 24, 1, count, fp) == count;
        remaining -= (uint32_t)count;
    }
    return fclose(fp) == 0 && ok;
}

static int movie(data_track *t, const entry *e, void *arg)
{
    media *m = arg;
    const char *ext = strrchr(e->name, '.');
    if (e->dir || !ext || strcmp(ext, ".FMV"))
        return 1;
    m->movies++;
    if (m->report)
        m->report(e->name);
    return extract_file(t, e, m->out, 1);
}

static int art(data_track *t, const entry *e, void *arg)
{
    const media *m = arg;
    const char *ext = strrchr(e->name, '.');
    if (e->dir || !ext || strcmp(ext, ".RAW"))
        return 1;
    if (m->report)
        m->report(e->name);
    return extract_file(t, e, m->out, 0);
}

static int wave(const char *cue, const tr1psx_files *files, const track *t, int id, const char *out)
{
    char path[TR1PSX_PATH];
    if (!disc_path(path, sizeof path, cue, files->name[t->file]))
        return 0;
    FILE *in = fopen(path, "rb");
    if (!in)
        return 0;
    int n = snprintf(path, sizeof path, "%s/audio/1/track_%02d.wav", out, id);
    FILE *fp = n < 0 || (size_t)n >= sizeof path ? NULL : fopen(path, "wb");
    uint32_t size = (uint32_t)(t->end - t->start) * SECTOR;
    unsigned char header[44] = {
        'R','I','F','F',0,0,0,0,'W','A','V','E','f','m','t',' ',16,0,0,0,1,0,2,0,
        0x44,0xac,0,0,0x10,0xb1,2,0,4,0,16,0,'d','a','t','a',0,0,0,0
    };
    write32(header + 4, size + 36);
    write32(header + 40, size);
    int ok = fp && !fseeko(in, (int64_t)t->start * SECTOR, SEEK_SET) &&
             fwrite(header, 1, sizeof header, fp) == sizeof header;
    unsigned char buf[SECTOR * 16];
    while (ok && size) {
        size_t count = size < sizeof buf ? size : sizeof buf;
        ok = fread(buf, 1, count, in) == count && fwrite(buf, 1, count, fp) == count;
        size -= (uint32_t)count;
    }
    fclose(in);
    return fp && fclose(fp) == 0 && ok;
}

const char *tr1psx_extract(const char *cue, const char *out, tr1psx_files *files,
                           void (*report)(const char *name))
{
    track tracks[MAX_TRACKS] = {{0}};
    memset(files, 0, sizeof *files);
    if (!read_cue(cue, files, tracks))
        return "Expected a complete USA Tomb Raider CUE/BIN image (one MODE2 track, 56 audio tracks)";
    data_track t;
    if (!open_data_track(cue, files, &tracks[0], &t))
        return "Couldn't read the PlayStation data track";
    media m = { .out = out, .report = report };
    const char *error = NULL;
    if (!is_usa_disc(&t, &m))
        error = "The PlayStation disc isn't the supported USA Tomb Raider release (SLUS-00152)";
    else if (!walk(&t, &m.fmv, movie, &m) || m.movies != 10 ||
             !walk(&t, &m.deldata, art, &m))
        error = "Couldn't extract all PlayStation Tomb Raider movies and loading art";
    fclose(t.fp);
    if (error)
        return error;
    /* Physical track numbers equal OpenLara's cue IDs for this verified edition.
     * Keep the GOG title, cutscene audio and ambience, including the Cistern loop. */
    static const unsigned char cues[] = {
        3, 4, 6, 7, 8, 9, 10, 11, 12, 13, 15, 16, 17, 18, 20,
        26, 27, 28, 29, 30, 31, 32, 33, 34, 35, 36, 37, 38, 39, 40, 41, 42, 43,
        45, 47, 48, 49, 50, 51, 52, 53, 54, 55, 56
    };
    for (size_t i = 0; i < sizeof cues; i++) {
        if (report) {
            char name[32];
            snprintf(name, sizeof name, "track_%02d.wav", cues[i]);
            report(name);
        }
        if (!wave(cue, files, &tracks[cues[i] - 1], cues[i], out))
            return "Couldn't extract the PlayStation Tomb Raider audio cues";
    }
    return NULL;
}
