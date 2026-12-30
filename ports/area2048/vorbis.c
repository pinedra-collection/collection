// Some early Ogg streams are unsupported by the runtime's stb_vorbis.
// Present decoded samples as a seekable WAV to keep SDL_mixer playback,
// looping, volume, pause and lifetime management intact.
#include <SDL.h>
#include <SDL_mixer.h>
#include <vorbis/vorbisfile.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

typedef struct {
    OggVorbis_File vf;
    Uint8 header[44];
    Sint64 pos, size;
    int stride;
} Track;

static Sint64 SDLCALL length(SDL_RWops *rw) {
    return ((Track *)rw->hidden.unknown.data1)->size;
}

static Sint64 SDLCALL seek_track(SDL_RWops *rw, Sint64 offset, int whence) {
    Track *t = rw->hidden.unknown.data1;
    Sint64 base;
    switch (whence) {
    case RW_SEEK_SET: base = 0; break;
    case RW_SEEK_CUR: base = t->pos; break;
    case RW_SEEK_END: base = t->size; break;
    default: return -1;
    }
    if (offset < -base || offset > t->size - base) return -1;
    Sint64 pos = base + offset;
    if (pos == t->pos) return pos;
    Sint64 pcm = pos <= 44 ? 0 : pos - 44;
    if (pcm % t->stride || (pos < t->size && ov_pcm_seek(&t->vf, pcm / t->stride))) return -1;
    return t->pos = pos;
}

static size_t SDLCALL read_track(SDL_RWops *rw, void *out, size_t size, size_t n) {
    Track *t = rw->hidden.unknown.data1;
    if (!size) return 0;
    size_t bytes = SDL_min(n, (size_t)(t->size - t->pos) / size) * size;
    size_t done = 0;
    if (t->pos < 44) {
        done = SDL_min(bytes, (size_t)(44 - t->pos));
        memcpy(out, t->header + t->pos, done);
    }
    while (done < bytes) {
        int stream;
        long got = ov_read(&t->vf, (char *)out + done, (int)SDL_min(bytes - done, 16384u),
                           0, 2, 1, &stream);
        if (got <= 0) break;
        done += got;
    }
    t->pos += done;
    return done / size;
}

static int SDLCALL close_track(SDL_RWops *rw) {
    Track *t = rw->hidden.unknown.data1;
    ov_clear(&t->vf);
    SDL_free(t);
    SDL_FreeRW(rw);
    return 0;
}

static void put32(Uint8 *p, Uint32 v) {
    v = SDL_SwapLE32(v);
    memcpy(p, &v, 4);
}

Mix_Music *__real_Mix_LoadMUS(const char *);
Mix_Music *__wrap_Mix_LoadMUS(const char *path) {
    Mix_Music *music = __real_Mix_LoadMUS(path);
    if (music) return music;
    fprintf(stderr, "%s: %s, trying libvorbisfile\n", path, Mix_GetError());
    Track *t = SDL_calloc(1, sizeof(*t));
    if (!t) {
        fprintf(stderr, "%s: cannot allocate Vorbis track\n", path);
        return NULL;
    }
    int error = ov_fopen(path, &t->vf);
    if (error) {
        fprintf(stderr, "%s: ov_fopen failed (%d)\n", path, error);
        SDL_free(t);
        return NULL;
    }
    vorbis_info *info = ov_info(&t->vf, -1);
    ogg_int64_t frames = ov_pcm_total(&t->vf, -1);
    if (!info || info->rate != 44100 || info->channels < 1 || info->channels > 2 ||
        frames <= 0 || frames > (INT32_MAX - 44) / 4 || ov_streams(&t->vf) != 1) {
        fprintf(stderr, "%s: unsupported Vorbis track (%ld Hz, %d channels, %lld frames, %ld streams), "
                        "expected one nonempty 44100 Hz mono or stereo stream fitting a WAV file\n",
                path, info ? info->rate : 0L, info ? info->channels : 0,
                (long long)frames, ov_streams(&t->vf));
        ov_clear(&t->vf);
        SDL_free(t);
        return NULL;
    }
    SDL_RWops *rw = SDL_AllocRW();
    if (!rw) {
        fprintf(stderr, "%s: SDL_AllocRW failed (%s)\n", path, SDL_GetError());
        ov_clear(&t->vf);
        SDL_free(t);
        return NULL;
    }
    t->stride = 2 * info->channels;
    t->size = 44 + frames * t->stride;
    Uint8 *h = t->header;
    memcpy(h, "RIFF", 4);
    put32(h + 4, t->size - 8);
    memcpy(h + 8, "WAVEfmt ", 8);
    put32(h + 16, 16);
    h[20] = 1;
    h[22] = info->channels;
    put32(h + 24, info->rate);
    put32(h + 28, info->rate * t->stride);
    h[32] = t->stride;
    h[34] = 16;
    memcpy(h + 36, "data", 4);
    put32(h + 40, t->size - 44);
    rw->type = SDL_RWOPS_UNKNOWN;
    rw->hidden.unknown.data1 = t;
    rw->size = length;
    rw->seek = seek_track;
    rw->read = read_track;
    rw->write = NULL;
    rw->close = close_track;
    SDL_ClearError();
    music = Mix_LoadMUSType_RW(rw, MUS_WAV, 1);
    if (!music) fprintf(stderr, "%s: %s\n", path, Mix_GetError());
    return music;
}
