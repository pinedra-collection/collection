/* bgtest.c - the background check's reading of /proc (bgcheck.c) on the host: a process line whose name
 * holds parentheses and blanks, the names of scripts by their interpreters, and a measurement of three
 * programs (one that spins, one that keeps starting short programs and waits for them, as a shell
 * script's loop does, one that wakes up often), which must come out as such. Status 0 when all pass.
 *
 *     cc -std=gnu11 -Wall -Wextra -pthread -o bgtest tests/bgtest.c && ./bgtest
 */
#include "../bgcheck.c"

#include <signal.h>
#include <sys/stat.h>
#include <sys/wait.h>

static int fails;
#define CHECK(c, ...) do { if (!(c)) { printf("FAIL: " __VA_ARGS__); printf("\n"); fails++; } } while (0)

static double now_s(void) { return mono(); }

static void spin(double s)
{
    double end = now_s() + s;
    volatile unsigned x = 0;
    while (now_s() < end)
        x++;
}

/* a program in a process of its own whose parent is not this one (the measurement leaves this one's
 * children out): forked twice, its number through a pipe */
static int detached(void (*body)(void))
{
    int fd[2];
    if (pipe(fd))
        return -1;
    pid_t c = fork();
    if (c == 0) {
        pid_t g = fork();
        if (g == 0) {
            close(fd[0]);
            close(fd[1]);
            body();
            _exit(0);
        }
        ssize_t w = write(fd[1], &g, sizeof g);
        (void)w;
        _exit(0);
    }
    pid_t g = -1;
    if (read(fd[0], &g, sizeof g) != sizeof g)
        g = -1;
    close(fd[0]);
    close(fd[1]);
    waitpid(c, NULL, 0);
    return g;
}

static void spinner(void) { spin(6); }
static void forker(void)
{
    double end = now_s() + 6;
    while (now_s() < end) {
        pid_t k = fork();
        if (k == 0) {
            spin(0.02);
            _exit(0);
        }
        waitpid(k, NULL, 0);
    }
}
/* a daemon without a pid file, found by its script's name (script_pid): bash running a file of that name */
static char script_path[256];
static void scripted(void)
{
    execl("/bin/bash", "bash", script_path, "daemon", (char *)NULL);
}
/* a parent whose child spins 1.6 s, then ends a while later: the parent waits for it, so the child's whole
 * time lands in the parent's child time at once (as a daemon's in init's when the daemon is stopped) */
static void reaper(void)
{
    pid_t k = fork();
    if (k == 0) {
        spin(1.6);
        usleep(600000);
        _exit(0);
    }
    waitpid(k, NULL, 0);
    sleep(4);
}
static void waker(void)
{
    double end = now_s() + 6;
    while (now_s() < end)
        usleep(5000);
}

int main(void)
{
    /* the line's name and fields */
    char comm[16], st;
    unsigned long long f[19];
    const char *line = "4321 (a (b) c) S 77 4321 4321 0 -1 4194560 100 0 0 0 250 50 30 20 20 0 1 0 12345 "
                       "1000 10 18446744073709551615 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0\n";
    int n = stat_fields(line, comm, sizeof comm, &st, f, 19);
    CHECK(n == 19, "stat_fields read %d fields", n);
    CHECK(!strcmp(comm, "a (b) c"), "the name with parentheses: \"%s\"", comm);
    CHECK(st == 'S', "the state: %c", st);
    CHECK(f[0] == 77 && f[10] == 250 && f[11] == 50 && f[12] == 30 && f[13] == 20 && f[18] == 12345,
          "the parent, utime, stime, cutime, cstime, the start: %llu %llu %llu %llu %llu %llu",
          f[0], f[10], f[11], f[12], f[13], f[18]);

    /* the names */
    static const struct { const char *comm, *cmd; int len; const char *want; } NM[] = {
        { "bash", "bash\0/media/fat/Scripts/danik_hybrid_ports.sh\0daemon", 52, "danik_hybrid_ports.sh" },
        { "bash", "bash\0-c\0while :; do sleep 1; done", 33, "bash -c" },
        { "python3", "python3\0-u\0/media/fat/Scripts/x/tool.py", 39, "tool.py" },
        { "sh", "/bin/sh\0-e\0/etc/init.d/S99thing\0start", 37, "S99thing" },
        { "pinedrad.sh", "/bin/bash\0/media/fat/pinedra/pinedrad.sh\0--detached", 51, "pinedrad.sh" },
        { "sleep", "sleep\0" "0.5", 9, "sleep" },
        { "bash", "-bash", 5, "bash" },
    };
    for (size_t i = 0; i < sizeof NM / sizeof *NM; i++) {
        char out[48], cmd[128];
        memcpy(cmd, NM[i].cmd, (size_t)NM[i].len);
        cmd[NM[i].len] = 0;
        script_name(NM[i].comm, cmd, NM[i].len, out, sizeof out);
        CHECK(!strcmp(out, NM[i].want), "%s's name: \"%s\", wanted \"%s\"", NM[i].comm, out, NM[i].want);
    }

    /* a daemon found by its script */
    snprintf(script_path, sizeof script_path, "/tmp/bgtest-%d/Master_Daemon.sh", (int)getpid());
    char dir[256];
    snprintf(dir, sizeof dir, "/tmp/bgtest-%d", (int)getpid());
    mkdir(dir, 0700);
    FILE *sf = fopen(script_path, "w");
    if (sf) {
        fputs("#!/bin/bash\nsleep 5\n", sf);
        fclose(sf);
    }
    int sd = detached(scripted);
    usleep(300000);
    int found = script_pid("Master_Daemon.sh");
    CHECK(sd > 0 && found == sd, "the script's daemon: found %d, it is %d", found, sd);
    CHECK(!script_pid("aster_Daemon.sh"), "a name's tail alone is not the script");
    kill(sd, SIGKILL);
    unlink(script_path);
    rmdir(dir);

    /* a measurement: three programs, sampled 2 s apart */
    snaps = calloc(BG_SLOTS, sizeof *snaps);
    hz = sysconf(_SC_CLK_TCK);
    int sp = detached(spinner), fk = detached(forker), wk = detached(waker);
    CHECK(sp > 0 && fk > 0 && wk > 0, "the three programs did not start");
    usleep(300000);
    sample(&snaps[0]);
    cur = 0;
    usleep(2000000);
    sample(&snaps[1]);
    cur = 1;
    measure();
    bg_entry e[BG_LIST];
    float win;
    int ne = bg_result(e, BG_LIST, &win);
    CHECK(win > 1.8f && win < 2.6f, "the window: %.2f s", win);
    float cs = -1, cf = -1, rw = -1;
    for (int i = 0; i < ne && i < 8; i++)
        printf("  %6.1f %%  %7.1f runs/s  %d %s\n", e[i].cpu, e[i].runs, e[i].pid, e[i].name);
    for (int i = 0; i < nall; i++) {        /* (every program measured: a busy host's others may come first) */
        if (all[i].pid == sp) cs = all[i].cpu;
        if (all[i].pid == fk) cf = all[i].cpu;
        if (all[i].pid == wk) rw = all[i].runs;
    }
    printf("  spinner %.1f %%, forker %.1f %%, waker %.1f runs/s\n", cs, cf, rw);
    CHECK(cs > 50, "the spinner's processor time: %.1f %%", cs);
    CHECK(cf > 30, "the time of the programs the forker waited for, counted as its own: %.1f %%", cf);
    CHECK(rw > 50, "the waker's runs: %.1f a second", rw);
    kill(sp, SIGKILL);
    kill(fk, SIGKILL);
    kill(wk, SIGKILL);

    /* a long-running child that ended between two samples: its time from before the window is not its
     * parent's in the window (it was measured itself, the samples before) */
    memset(snaps, 0, BG_SLOTS * sizeof *snaps);
    int rp = detached(reaper);
    usleep(1800000);                    /* its child has spun 1.6 s and sleeps */
    sample(&snaps[0]);
    cur = 0;
    usleep(1500000);                    /* the child ended, its parent took it */
    sample(&snaps[1]);
    cur = 1;
    measure();
    float cr = 0;
    for (int i = 0; i < nall; i++)
        if (all[i].pid == rp)
            cr = all[i].cpu;
    printf("  the parent of a child that ended: %.1f %%\n", cr);
    CHECK(cr < 20, "the time its ended child had before the window, counted as the parent's: %.1f %%", cr);
    kill(rp, SIGKILL);
    if (!fails)
        printf("bgtest: all passed\n");
    return fails != 0;
}
