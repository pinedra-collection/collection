// Aeron mixes 48 kHz stereo. Let SDL2 pull from an unbound SDL3 stream so
// the mixer keeps its own stream lock, callback and playback counters.
#include "internal.h"
#include "io.h"
#include <aeron/audio_decode.h>
#ifdef XW_AUDIO_PROFILE
#include "audio_profile.h"
#include <stdlib.h>
#endif

static void pull(void *data, uint8_t *bytes, int length)
{
#ifdef XW_AUDIO_PROFILE
    uint64_t start = audio_cpu_ns();
#endif
    int n = SDL_GetAudioStreamData(data, bytes, length);
    if (n < 0) n = 0;
    SDL_memset(bytes + n, 0, length - n);
#ifdef XW_AUDIO_PROFILE
    audio_record_pull(start, bytes, n);
#endif
}

static SDL_AudioStream *open_stream(const SDL_AudioSpec *spec, SDL_AudioStreamCallback callback)
{
    SDL_AudioStream *stream = SDL_CreateAudioStream(spec, spec);
    if (!stream) return NULL;
    if (!SDL_SetAudioStreamGetCallback(stream, callback, NULL) || !io_audio(pull, stream)) {
        SDL_DestroyAudioStream(stream);
        return NULL;
    }
    return stream;
}

#define SDL_OpenAudioDeviceStream(device, spec, callback, user) open_stream(spec, callback)
#define SDL_PauseAudioStreamDevice(stream) io_pause(1)
#ifdef XW_AUDIO_PROFILE
// Keep game events running but leave the output device paused for comparison.
#define SDL_ResumeAudioStreamDevice(stream) (getenv("XW_NO_OUTPUT") || io_pause(0))
#else
#define SDL_ResumeAudioStreamDevice(stream) io_pause(0)
#endif
#define SDL_DestroyAudioStream(stream) do { io_close_audio(); SDL_DestroyAudioStream(stream); } while (0)
#ifdef XW_AUDIO48
#include "pcm48.h"
#include "mixer48.inc"
#else
#include <audio.c>
#endif

#ifdef XW_AUDIO_PROFILE
uint64_t audio_underruns(void)
{
    uint64_t n = 0;
    SDL_LockMutex(g_audio.lock);
    for (int i = 0; i < AERON_AUDIO_MAX_STREAMS; ++i)
        if (g_audio.streams[i].in_use) n += g_audio.streams[i].underruns;
    SDL_UnlockMutex(g_audio.lock);
    return n;
}
#endif

// Only the Windows edition streams external CD tracks through FFmpeg.
AeronAudioDecoder *Aeron_AudioDecoderOpen(AeronVfs *v, AeronVfsRoot r, const char *path) { return NULL; }
AeronAudioDecoder *Aeron_AudioDecoderOpenFile(AeronFile *file, const char *name)
{
    if (file) AeronVfs_Close(file);
    return NULL;
}
void Aeron_AudioDecoderClose(AeronAudioDecoder *d) {}
void Aeron_AudioDecoderGetInfo(const AeronAudioDecoder *d, AeronAudioDecoderInfo *info)
{
    *info = (AeronAudioDecoderInfo){0};
}
size_t Aeron_AudioDecoderRead(AeronAudioDecoder *d, int16_t *pcm, size_t frames) { return 0; }
int Aeron_AudioDecoderSeekUs(AeronAudioDecoder *d, int64_t pos) { return 0; }
