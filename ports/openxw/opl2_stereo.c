// The generated nine-channel core supplies RSM_FRAC and the original fallback.
#include "opl2.inc"

// AdLib always consumes the first stereo pair. At the MiSTer device rate
// a constant divisor lets Cortex-A9 avoid software division while retaining
// the chip's original integer interpolation and one-tick right-channel delay.
void XwOPL2_GenerateStereo(opl3_chip *chip, int16_t *out)
{
    const int32_t ratio = (48000 << RSM_FRAC) / 49716;
    if (chip->rateratio != ratio) {
        OPL3_GenerateResampled(chip, out);
        return;
    }
    while (chip->samplecnt >= ratio) {
        chip->oldsamples[0] = chip->samples[0];
        chip->oldsamples[1] = chip->samples[1];
        OPL3_Generate4Ch(chip, chip->samples);
        chip->samplecnt -= ratio;
    }
    for (int i = 0; i < 2; ++i) {
        out[i] = (int16_t)((chip->oldsamples[i] * (ratio - chip->samplecnt)
                          + chip->samples[i] * chip->samplecnt) / ratio);
    }
    chip->samplecnt += 1 << RSM_FRAC;
}
