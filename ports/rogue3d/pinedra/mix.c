#include "rs3d_decls.h"

extern const byte *asset_data(const char *name);
extern uint asset_size(const char *name);
extern void lock_mix(void);
extern void unlock_mix(void);

enum { RATE = 48000, BLOCK = RATE / 100, VOICES = 32, LINES = 8, RING = 8 * 160 };
#define INVALID_ID 0xffffffffu

byte outputActive, outputPaused;
SAL_MIX0_VOICE salMix0Voice[64];

static _Thread_local uint depth;
uint pinedra_effect_starts;
static uint periods, peak, spoken;
static short block[BLOCK * 2];
static int cursor = BLOCK;
static byte *speech;
static uint speech_size, serial;
static short pcm[LINES][RING + 4];
static uint length[LINES];

void hwDisableIrq(void)
{
    if (depth++ == 0)
        lock_mix();
}

void hwEnableIrq(void)
{
    if (--depth == 0)
        unlock_mix();
}

uint hwInit(HWND hwnd, uint *rate, ushort voices, uchar studios, uint delay, uint flags)
{
    outputBlockFrames = BLOCK;
    uint result = salSetupMixer(salMix0Voice, voices, *rate, 0x11, studios, BLOCK, delay, flags);
    if (result)
        return result;

    sndPlayBackInfo.frq = *rate;
    sndPlayBackInfo.bits = 16;
    sndPlayBackInfo.stereo = 1;
    outputActive = 1;
    return 0;
}

void hwExit(void)
{
    outputActive = 0;
    salExitMixer();
}

void load_effects(void)
{
    SDIR_DATA *dir = (SDIR_DATA *)asset_data("sound/sdir_snd");
    void *bank = (void *)asset_data("sound/samp_snd");
    GROUP_DATA *proj = (GROUP_DATA *)asset_data("sound/proj_snd");
    POOL_DATA *pool = (POOL_DATA *)asset_data("sound/pool_snd");

    if (!dir || !bank || !proj || !pool || asset_size("sound/sdir_snd") != 4300 ||
        asset_size("sound/samp_snd") != 9783626 || asset_size("sound/proj_snd") != 47956 ||
        asset_size("sound/pool_snd") != 37392)
        return;

    if (sndInit(RATE, VOICES, 0, VOICES, 1, 0, 1, NULL))
        return;

    if (!sndPushGroup(proj, 36, bank, dir, pool)) {
        sndQuit();
        return;
    }

    sndVolume(127, 0, 0xfe);
}

static uint big32(const byte *p)
{
    return (uint)p[0] << 24 | p[1] << 16 | p[2] << 8 | p[3];
}

static void release_line(stream_slot *s)
{
    if (s->state && s->stid != INVALID_ID)
        sndStreamFree(s->stid);
    s->state = 0;
}

void stream_exit(void)
{
    hwDisableIrq();
    for (int i = 0; i < LINES; ++i)
        release_line(&stream_slots[i]);
    speech = NULL;
    hwEnableIrq();
}

void stream_init(void)
{
    stream_exit();
}

bool stream_set_package(void *package, int thread_id)
{
    speech_size = asset_size("speech");
    if (!package || speech_size != 3265508 || big32(package) != 546)
        return false;

    speech = package;
    return true;
}

uint stream_start(uint sample, uint frq, byte prio, byte vol, byte pan, byte span, byte fxvol)
{
    if (!sndActive || !speech || sample >= big32(speech))
        return INVALID_ID;

    uint off = big32(speech + 4 + sample * 4) & 0xffffff;
    if (off > speech_size - 1024)
        return INVALID_ID;

    byte *src = speech + off;
    uint blocks = big32(src + 4) >> 16;
    uint rate = frq ? frq : big32(src + 4) & 65535;
    uint words = big32(src + 8) & 0xffffff;
    if (!blocks || blocks >= 1400 || (rate != 8000 && rate != 16000) ||
        !words || words > (speech_size - off) / 4)
        return INVALID_ID;

    hwDisableIrq();
    uint handle = INVALID_ID;
    for (int i = 0; i < LINES; ++i) {
        stream_slot *s = &stream_slots[i];
        if (s->state)
            continue;

        if (++serial == INVALID_ID)
            serial = 1;

        s->handle = handle = serial;
        s->state = 1;
        s->stid = INVALID_ID;
        s->prio = prio;
        s->frq = rate;
        s->vol = vol;
        s->pan = pan;
        s->span = span;
        s->fxvol = fxvol;
        s->played_samples = 0;
        length[i] = blocks * 160;
        s->duration = (float)length[i] / rate;
        stream_decoder_init(&s->decoder, src, pcm[i], RING);
        break;
    }
    hwEnableIrq();
    return handle;
}

static stream_slot *find_line(uint handle)
{
    for (int i = 0; i < LINES; ++i)
        if (stream_slots[i].state && stream_slots[i].handle == handle)
            return &stream_slots[i];
    return NULL;
}

bool stream_stop(uint handle)
{
    hwDisableIrq();
    stream_slot *s = find_line(handle);
    if (s)
        release_line(s);
    hwEnableIrq();
    return s != NULL;
}

bool stream_is_busy(uint handle)
{
    hwDisableIrq();
    bool busy = find_line(handle) != NULL;
    hwEnableIrq();
    return busy;
}

bool stream_set_mix(uint handle, byte vol, byte pan, byte span, byte fx)
{
    hwDisableIrq();
    stream_slot *s = find_line(handle);
    if (s) {
        s->vol = vol;
        s->pan = pan;
        s->span = span;
        s->fxvol = fx;
        if (s->stid != INVALID_ID)
            sndStreamMixParameter(s->stid, vol, pan, span, fx);
    }
    hwEnableIrq();
    return s != NULL;
}

float stream_get_time(uint handle, float *duration)
{
    hwDisableIrq();
    stream_slot *s = find_line(handle);
    float elapsed = s ? (float)s->played_samples / s->frq : 0;
    *duration = s ? s->duration : 0;
    hwEnableIrq();
    return elapsed;
}

bool stream_buffer_callback(short *a, uint n, short *b, uint m, uint i)
{
    stream_slot *s = &stream_slots[i];
    stream_decoder_consume(&s->decoder, n + m);
    s->played_samples += n + m;
    return false;
}

static void update_lines(void)
{
    for (int i = 0; i < LINES; ++i) {
        stream_slot *s = &stream_slots[i];
        if (!s->state)
            continue;

        if (s->played_samples >= length[i]) {
            release_line(s);
            continue;
        }

        stream_decoder *d = &s->decoder;
        // The original decoder can read past short clips while priming the ring.
        uint remaining = length[i] - d->decode_pos;
        d->blocks_per_pass = remaining < 320 ? remaining / 160 : 2;
        if (remaining) {
            stream_decoder_update(d);
            if (d->decode_pos == length[i])
                memset(pcm[i] + length[i] % RING, 0, 160 * sizeof(short));
        }

        if (s->stid == INVALID_ID && (d->state == 2 || d->decode_pos == length[i])) {
            d->state = 2;
            stream_decoder_play(d);
            s->stid = sndStreamAlloc(s->prio, pcm[i], RING, s->frq, s->vol, s->pan,
                                     s->span, s->fxvol, stream_buffer_callback, i);
            if (s->stid == INVALID_ID)
                release_line(s);
            else
                ++spoken;
        }
    }
}

static void render_block(void)
{
    static unsigned tick;
    if (!outputActive || !sndActive || outputPaused) {
        memset(block, 0, sizeof(block));
        return;
    }

    update_lines();
    if (tick++ % 4 == 0)
        s3dHandle();

    streamCorrectLoops();
    synthHandle();
    salMixOutput(salMix0Voice, BLOCK, block);
    streamHandle();

    for (int i = 0; i < BLOCK * 2; ++i) {
        uint level = block[i] < 0 ? -block[i] : block[i];
        if (level > peak)
            peak = level;
    }
}

void mix_audio(short *out, int frames)
{
    // SDL already holds the audio device lock on this thread.
    ++depth;
    ++periods;
    while (frames > 0) {
        if (cursor == BLOCK) {
            render_block();
            cursor = 0;
        }
        int count = frames < BLOCK - cursor ? frames : BLOCK - cursor;
        memcpy(out, block + cursor * 2, count * 2 * sizeof(short));
        out += count * 2;
        cursor += count;
        frames -= count;
    }
    --depth;
}

void sound_stats(void)
{
    hwDisableIrq();
    uint high = peak, calls = periods, active = pinedra_effect_starts, lines = spoken;
    peak = 0;
    hwEnableIrq();
    printf("audio callbacks %u peak %u effects %u radio %u\n", calls, high, active, lines);
}
