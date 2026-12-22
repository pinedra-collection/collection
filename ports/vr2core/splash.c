/* splash.c - Pinedra: the SPEC VR2 core's start animation for a game that has none of its own. A start script on this
   core runs it right before the game's program (ports/CORES.md, "Start animation").

   The animation, its sound and the rule when it plays are pnd_splash.c's of Pinedra's ports for this core: once after
   the core was loaded, not with "splash=0" in Pinedra Collection's settings (its Start animation switch), and a button
   ends it. That file draws from inside a port, through the port's access to the core, which reads the graphics chip's
   registers and texture memory at the machine's own addresses. This program puts plain memory there, as a port does for
   its game, and plays the animation. Nothing of a game runs here.

   Status: 0 played, or nothing to play. The core's own ends are pnd_vr2.c's: 75 another core was loaded meanwhile (3 where it
   was seen at a wait), 6 it
   stopped answering, 7 it did not start. */
#define _GNU_SOURCE
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/mman.h>

#include "machine.h"
#include "pnd_runtime.h"

/* what pnd_vr2.c asks of a port: the end of a render raised to the game, a mark in the port's record of events and its
   sound statistics (nothing here), the place up to which the parameters are complete (all of what was written), and the port's
   count of frames */
void hw_raise(int bit) { (void)bit; }
void pnd_ev(int what, int arg) { (void)what, (void)arg; }
void pnd_lost_stats(void) { }
uint32_t pnd_models_ta_limit(uint32_t off) { return off; }
unsigned long port_frames;

static int plain(uint32_t at, uint32_t size)
{
    return mmap((void *)(uintptr_t)at, size, PROT_READ | PROT_WRITE, MAP_FIXED_NOREPLACE | MAP_PRIVATE | MAP_ANONYMOUS, -1, 0) ==
           (void *)(uintptr_t)at;
}

int main(void)
{
    /* the chip's registers, and its texture memory's two windows */
    if (!plain(0xA05F8000u, 0x2000) || !plain(0xA4000000u, PORT_VRAM_SIZE) || !plain(0xA5000000u, PORT_VRAM_SIZE)) {
        perror("splash: the graphics chip's addresses");
        return 1;
    }
    setenv("PND_VR2", "1", 1);
    pnd_splash();
    return 0;
}
