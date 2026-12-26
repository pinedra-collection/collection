// Floppy BLAST has 37 records. The CD loader expects 72 before engine loops.
// The 34 radio calls are in the same order, starting at record 4 instead of 39.
#include <stdio.h>
#include "menu.h"
#include "xw_runtime/runtime/profile.h"
#include "xw_runtime/storage/storage.h"
#include "xw/audio/fsfx.h"
#include "xw/util/memory.h"
#include "xw_runtime/runtime/flight_dispatch.h"
#include "xw_runtime/runtime/port.h"
#include "xw_runtime/storage/file_io.h"
#include <string.h>

#include <landru/fourcc.h>
#include <landru/sound.h>
#include "xw/audio/soundext.h"

// Floppy BLAS stores the VOC blocks inside SBL/WVdt. Replace only the
// in-memory envelope. The floppy's 27 byte prefix has space for the VOC header.
static int voc(uint8_t *bytes, uint32_t size)
{
    static const uint8_t header[] = "Creative Voice File\x1a\x1a\x00\x0a\x01\x29\x11";
    if (!bytes || size < 34 || memcmp(bytes, "SBL ", 4) || memcmp(bytes + 19, "WVdt", 4) ||
        bytes[27] != 1 || bytes[size-1] != 0) return 0;
    uint32_t block = bytes[28] | (bytes[29] << 8) | (bytes[30] << 16);
    if (block < 2 || block > size-32) return 0;
    memmove(bytes+26, bytes+27, size-27);
    memcpy(bytes, header, 26);
    return 1;
}

Sound *__real_soundext_LoadSpeech(int, int16_t, SoundUserFunc, int);
Sound *__wrap_soundext_LoadSpeech(int index, int16_t value, SoundUserFunc callback, int unused)
{
    if (!XwProfile_DosFrontend() || editions_has_cd() || !XwStorage_HasInstallation(XW_GAME_VERSION_93))
        return __real_soundext_LoadSpeech(index, value, callback, unused);
    if ((unsigned)index >= XW_SHELL_SPEECH_COUNT) return NULL;
    const char *name = g_shellSpeechResourceNames[index];
    Sound *s = xsound_Res_Sound_Data(g_shellSpeechResourceFile, MK4CC('B','L','A','S'), name, digitalSound);
    if (!s) return NULL;
    uint8_t *bytes = xmemhdl_Lock_Handle(s->data);
    int ok = voc(bytes, s->size);
    if (bytes) xmemhdl_Unlock_Handle(s->data);
    if (!ok) {
        xsound_Free_Playing_Sound(s, 0);
        return NULL;
    }
    s->size--;
    s->res_type = FOURCC_VOIC;
    xsound_Set_Sound_User_Function(s, callback);
    s->var1 = value;
    s->var2 = 1;
    return s;
}

uint16_t __real_Dos94_fsfx_loadsfx(const char *path);
uint16_t __wrap_Dos94_fsfx_loadsfx(const char *path)
{
    if (editions_has_cd() || !XwStorage_HasInstallation(XW_GAME_VERSION_93))
        return __real_Dos94_fsfx_loadsfx(path);
    XwFlightMode_UnloadSounds();
    AeronFile *f = XwStorage_OpenInstallation(XW_GAME_VERSION_93, "RESOURCE/BLAST.LFD");
    struct { char type[4], name[8]; uint32_t size; } h;
    if (!f || XwFile_Read(&h, 1, sizeof h, f) != sizeof h || memcmp(h.type, "RMAP", 4) ||
        h.size != 37 * sizeof h || XwFile_Seek(f, h.size, SEEK_CUR)) goto fail;
    for (unsigned i = 0; i < 37; ++i) {
        if (XwFile_Read(&h, 1, sizeof h, f) != sizeof h || memcmp(h.type, "BLAS", 4) ||
            !h.size || h.size > 1024 * 1024) goto fail;
        if (i == 1) {
            if (XwFile_Seek(f, h.size, SEEK_CUR)) goto fail;
            continue;
        }
        unsigned slot = i == 0 ? 10 : i == 2 ? FSFX_TIE_FLYBY_SLOT : 39 + i;
        uint16_t handle = g_fsfxLoadedSoundHandles[slot] = Memory_AllocHandle(h.size, 0);
        void *bytes = handle ? Memory_LockHandle(handle) : NULL;
        if (!bytes || XwFile_Read(bytes, 1, h.size, f) != h.size || !voc(bytes, h.size)) goto fail;
    }
    XwFile_Close(f);
    g_fsfxLoaded = 1;
    return 36;
fail:
    if (f) XwFile_Close(f);
    XwFlightMode_UnloadSounds();
    XwPort_Fail("Could not read the 1993 B-Wing BLAST sound bank");
    return 0;
}
