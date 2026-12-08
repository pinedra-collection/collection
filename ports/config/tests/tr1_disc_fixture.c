/* A tiny synthetic mixed-mode disc for the install planner. No game assets. */
#include <stdint.h>
#include <stdio.h>
#include <string.h>

enum { RAW = 2352, DATA = 2048, DATA_FRAMES = 24, TRACKS = 57 };

static void le32(unsigned char *p, uint32_t n)
{
    for (int i = 0; i < 4; i++)
        p[i] = (unsigned char)(n >> (i * 8));
}

static unsigned record(unsigned char *p, const char *name, unsigned lba, unsigned bytes, int folder)
{
    size_t n = strlen(name);
    p[0] = (unsigned char)(33 + n + !(n & 1));
    le32(p + 2, lba);
    le32(p + 10, bytes);
    p[25] = folder ? 2 : 0;
    p[32] = (unsigned char)n;
    memcpy(p + 33, name, n);
    return p[0];
}

int main(int argc, char **argv)
{
    if (argc != 4)
        return 2;
    char cue[1024], bin[1024], executable[64], boot[128];
    if (snprintf(cue, sizeof cue, "%s/%s.cue", argv[1], argv[2]) >= (int)sizeof cue ||
        snprintf(bin, sizeof bin, "%s/%s.bin", argv[1], argv[2]) >= (int)sizeof bin ||
        snprintf(executable, sizeof executable, "%s;1", argv[3]) >= (int)sizeof executable ||
        snprintf(boot, sizeof boot, "BOOT = cdrom:%s;1\n", argv[3]) >= (int)sizeof boot)
        return 2;
    FILE *out = fopen(bin, "wb");
    if (!out)
        return 1;
    for (int frame = 0; frame < DATA_FRAMES + TRACKS - 1; frame++) {
        unsigned char raw[RAW] = {0};
        unsigned char *data = raw + 24;
        raw[15] = 2;
        if (frame == 16) {
            data[0] = 1;
            memcpy(data + 1, "CD001", 5);
            record(data + 156, "ROOT", 20, DATA, 1);
        } else if (frame == 20) {
            unsigned pos = record(data, "FMV", 21, DATA, 1);
            pos += record(data + pos, "DELDATA", 22, DATA, 1);
            pos += record(data + pos, executable, 23, 1, 0);
            record(data + pos, "SYSTEM.CNF;1", 23, (unsigned)strlen(boot), 0);
        } else if (frame == 23)
            memcpy(data, boot, strlen(boot));
        if (fwrite(raw, 1, sizeof raw, out) != sizeof raw)
            return 1;
    }
    if (fclose(out))
        return 1;
    out = fopen(cue, "w");
    if (!out)
        return 1;
    fprintf(out, "FILE \"%s.bin\" BINARY\n  TRACK 01 MODE2/2352\n    INDEX 01 00:00:00\n", argv[2]);
    for (int t = 2; t <= TRACKS; t++) {
        int frame = DATA_FRAMES + t - 2;
        fprintf(out, "  TRACK %02d AUDIO\n    INDEX 01 00:%02d:%02d\n", t, frame / 75, frame % 75);
    }
    return fclose(out) != 0;
}
