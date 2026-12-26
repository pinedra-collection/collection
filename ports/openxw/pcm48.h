#pragma once
#include <stddef.h>
#include <stdint.h>

// The iMUSE producer and SDL device now agree on the rate. Split at
// the ring boundary once per contiguous span instead of per sample.
static int mix_stereo48(float *mix, int frames, const int16_t *pcm, size_t capacity,
                        uint64_t read, uint64_t write, float gain)
{
    if (read >= write) return 0;
    if (write - read < (uint64_t)frames) frames = (int)(write - read);
    size_t index = read % capacity;
    for (int done = 0; done < frames; ) {
        size_t n = frames - done;
        if (n > capacity - index) n = capacity - index;
        for (size_t i = 0; i < 2*n; ++i)
            mix[2*done+i] += pcm[2*index+i] * gain;
        done += (int)n;
        index = 0;
    }
    return frames;
}
