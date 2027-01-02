#include "rs3d_decls.h"

extern void load_effects(void);
extern void mix_audio(short *, int);
extern const byte *asset_data(const char *);
extern void __real_hwInitSamplePlayback(uint, SAMPLE_INFO *, byte);

static int locked, tick, starts, samples;
static SAMPLE_INFO laser;

static void failed(const char *test, int line)
{
    printf("Failed %s at %d\n", test, line);
    exit(1);
}

#define CHECK(test) ((test) ? (void)0 : failed(#test, __LINE__))

void lock_mix(void)
{
    CHECK(!locked);
    locked = 1;
}

void unlock_mix(void)
{
    CHECK(locked);
    locked = 0;
}

void __wrap_hwInitSamplePlayback(uint voice, SAMPLE_INFO *sample, byte adsr)
{
    ++samples;
    if (sample->addr == laser.addr) {
        printf("laser %d at %d ms offset %u\n", starts + 1, tick * 10, sample->offset);
        CHECK(tick == starts * 2);
        CHECK(sample->offset == (starts == 3 ? 1000 : 0));
        ++starts;
    }
    __real_hwInitSamplePlayback(voice, sample, adsr);
}

static int render(int frames)
{
    short buffer[1024];
    CHECK(!locked);
    mix_audio(buffer, frames);
    int peak = 0;
    for (int i = 0; i < frames * 2; ++i) {
        int value = buffer[i] < 0 ? -buffer[i] : buffer[i];
        if (value > peak)
            peak = value;
    }
    return peak;
}

static void check_stereo(void)
{
    short buffer[960];
    ((float *)mixBus1)[0] = -40000;
    ((float *)mixBus0)[0] = 40000;
    StoreOutputFloat(buffer, 1);
    CHECK(buffer[0] == -32768 && buffer[1] == 32767);

    SND_LISTENER listener = {0};
    float origin[3] = {0}, ahead[3] = {0, 0, 1}, up[3] = {0, -1, 0};
    CHECK(sndAddListener(&listener, origin, origin, ahead, up, 2, 2, 50, 0, 127));
    for (int side = 0; side < 2; ++side) {
        float pos[3] = {side ? 4 : -4, 0, 2};
        CHECK(sndAddEmitter(NULL, pos, origin, 20, 0, 0, 2, 127, 0) != ~0u);
        int energy[2] = {0};
        for (int j = 0; j < 20; ++j) {
            mix_audio(buffer, 480);
            for (int k = 0; k < 960; ++k)
                energy[k % 2] += buffer[k] < 0 ? -buffer[k] : buffer[k];
        }
        printf("Emitter %d left %d right %d\n", side, energy[0], energy[1]);
        CHECK(energy[side] > energy[1 - side]);
        sndSilence();
        for (int j = 0; j < 20; ++j)
            render(480);
    }
    SND_EMITTER a = {0}, b = {0};
    sndAddEmitter(&a, ahead, origin, 20, 0, 0, 2, 127, 0);
    CHECK(sndRemoveEmitter(&a));
    sndAddEmitter(&b, ahead, origin, 20, 0, 0, 2, 127, 0);
    CHECK(!sndRemoveEmitter(&a));
    CHECK(emitterList == &b);
    CHECK(sndRemoveEmitter(&b));
    CHECK(sndRemoveListener(&listener));
}

int check_sound(void)
{
    load_effects();
    CHECK(sndIsInstalled());
    CHECK(mixFrq == 48000);
    CHECK(dataGetSample(177, &laser) == 0);
    for (int id = 2; id <= 4; ++id) {
        starts = 0;
        CHECK(sndFXStart(id, 127, 64) != ~0u);
        int audible = 0;
        for (tick = 0; tick < 100; ++tick)
            audible |= render(480);
        CHECK(audible);
        CHECK(starts == (1 << (id - 2)));
        sndSilence();
    }

    laser.addr = NULL;
    check_stereo();
    int count = 0;
    for (int id = 1; id <= 147; ++id) {
        samples = 0;
        uint voice = sndFXStart(id, 127, 64);
        int audible = 0;
        for (tick = 0; tick < 200; ++tick) {
            if (tick == 100)
                sndFXKeyOff(voice);
            audible |= render(480);
        }
        if (voice != ~0u && samples && audible)
            ++count;
        else
            printf("Effect %d voice %x starts %d peak %d\n", id, voice, samples, audible);
        sndSilence();
    }
    printf("Nonzero output for %d of 147 effects\n", count);
    CHECK(count == 147);

    stream_init();
    CHECK(stream_set_package((void *)asset_data("speech"), 0));
    CHECK(stream_start(546, 0, 255, 127, 64, 0, 0) == ~0u);
    int heard = 0;
    for (int i = 0; i < 546; ++i) {
        uint h = stream_start(i, 0, 255, 127, 64, 0, 0);
        CHECK(h != ~0u);
        float duration = 0;
        CHECK(stream_get_time(h, &duration) == 0 && duration > 0);
        int audible = 0, frames = 0;
        while (stream_is_busy(h)) {
            audible |= render(512);
            frames += 512;
            CHECK(frames < 48000 * (duration + 0.1f));
        }
        CHECK(frames >= 48000 * duration);
        if (audible)
            ++heard;
    }
    printf("Speech completed 546 clips, %d with nonzero output\n", heard);
    CHECK(heard == 546);
    for (int i = 0; i < 8; ++i)
        CHECK(stream_start(i + 1, 0, 255, 127, 64, 0, 0) != ~0u);
    CHECK(stream_start(9, 0, 255, 127, 64, 0, 0) == ~0u);
    for (int i = 0; i < 10; ++i)
        render(512);
    stream_exit();
    audio_FreeSndFiles();
    sndQuit();
    CHECK(!locked && !sndIsInstalled());
    return 0;
}
