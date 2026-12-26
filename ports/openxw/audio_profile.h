#pragma once
#include <stdint.h>
uint64_t audio_cpu_ns(void);
void audio_record_pull(uint64_t start, const uint8_t *pcm, int bytes);
uint64_t audio_underruns(void);
void audio_report(double seconds);
