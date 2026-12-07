/* bgcheck.h - what else uses the MiSTer's processor while Pinedra Collection runs: every other program's
 * time on a processor core and how often it gets one (its threads' runs on a core, which interrupt
 * whatever ran there), over the last 30 seconds, from /proc. A thread samples every 2 seconds. Not
 * counted: Pinedra Collection itself and the programs it starts, MiSTer's main program (on the other
 * core, part of every core) and the kernel's own threads. A script started as "bash FILE" is named by
 * its FILE, and the other projects' daemons that pinedrad.sh can hold during a game (HOLD_DAEMONS
 * there, BG_KNOWN here: the same four) by their project's name. The time of the short programs a
 * daemon starts is counted as its own once it has waited for them (the kernel's cutime and cstime). */
#ifndef PND_BGCHECK_H
#define PND_BGCHECK_H

#define BG_WINDOW 30                    /* seconds measured */
#define BG_NKNOWN 4

typedef struct {
    const char *name;                   /* as Pinedra Collection shows it */
    const char *pidfile;                /* where the daemon keeps its process number; NULL none: the script MARK
                                         * that bash or sh runs */
    const char *mark;                   /* what its command line holds (a stale file's number may be another's) */
} bg_daemon;
extern const bg_daemon BG_KNOWN[BG_NKNOWN];

typedef struct {
    char name[48];
    float cpu;                          /* percent of one core */
    float runs;                         /* times a second it got a core */
    int pid;
    int known;                          /* its place in BG_KNOWN, -1 another program */
    int spared;                         /* left at its priority during games: Pinedra's daemon and what it
                                         * started, init, the system programs of pinedra_idle.py's KEEP_NAMES */
} bg_entry;

/* starts the sampler (once); OUT: a file it writes the list into after each sample, for the bug report
 * (NULL none) */
void bg_start(const char *out);
/* the busiest programs, at most MAX of them, busiest first; *WINDOW the seconds they were measured over
 * (0 before the second sample) */
int bg_result(bg_entry *e, int max, float *window);
/* the process number of the daemon BG_KNOWN[k] when it runs, else 0 (as of the last sample) */
int bg_known_pid(int k);

#endif
