/* bgcheck.c - what else uses the MiSTer's processor while Pinedra Collection runs (bgcheck.h) */
#define _GNU_SOURCE
#include "bgcheck.h"

#include <dirent.h>
#include <fcntl.h>
#include <pthread.h>
#include <stdatomic.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/resource.h>
#include <sys/syscall.h>
#include <time.h>
#include <unistd.h>

/* the daemons pinedrad.sh holds during a game: its HOLD_DAEMONS, the same files and marks */
const bg_daemon BG_KNOWN[BG_NKNOWN] = {
    { "Hybrid ports", "/tmp/danik_hybrid_ports.pid", "danik_hybrid_ports.sh" },
    { "Zaparoo", "/tmp/zaparoo/core.pid", "zaparoo" },
    { "MisterZine", "/media/fat/misterzine/watch.pid", "misterzine" },
    { "MiSTer Frontier", NULL, "Master_Daemon.sh" },
    { "Remote (mrext)", "/tmp/remote.pid", "remote.sh" },
};

#define BG_STEP 2                               /* seconds between samples */
#define BG_SLOTS (BG_WINDOW / BG_STEP + 1)      /* the samples a window spans */
#define BG_PROCS 400                            /* the processes a sample keeps (a MiSTer runs about 100) */
#define BG_LIST 20                              /* the list kept: the file's, more than the page shows */

typedef struct {
    int pid, ppid;
    unsigned long long start;   /* when it started (ticks after the boot): a number used again is another program */
    unsigned long long run_ns;  /* its threads' time on a core (their schedstat) */
    unsigned long long ticks;   /* utime + stime: the same in ticks, which holds the threads that ended too */
    unsigned long long child;   /* cutime + cstime: the programs it started and waited for */
    unsigned long long runs;    /* its threads' runs on a core */
    char comm[16];
} bg_proc;

typedef struct {
    double t;                   /* when (CLOCK_MONOTONIC, seconds); 0 not taken yet */
    int n;
    bg_proc p[BG_PROCS];        /* by pid */
} bg_snap;

static bg_snap *snaps;          /* BG_SLOTS of them, a ring: the sampler's alone */
static int cur = -1;            /* the newest */
static pthread_mutex_t mx = PTHREAD_MUTEX_INITIALIZER;
static bg_entry list[BG_LIST];  /* the result (mx) */
static int nlist;
static float list_window;
static _Atomic int known_pid[BG_NKNOWN];
static const char *out_path;
static long hz = 100;

static double mono(void)
{
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return ts.tv_sec + ts.tv_nsec / 1e9;
}

/* a file of /proc, its bytes (a command line's NULs too) and a NUL after them; their count, -1 none */
static int read_bytes(const char *path, char *buf, size_t n)
{
    int fd = open(path, O_RDONLY);
    if (fd < 0)
        return -1;
    ssize_t r = read(fd, buf, n - 1);
    close(fd);
    if (r < 0)
        return -1;
    buf[r] = 0;
    return (int)r;
}

/* /proc/PID/stat: its name (between the first "(" and the last ")": a name may hold either), its state,
 * then the fields after that: F[i] is field 4 + i (the parent 4, the flags 9, utime 14, stime 15,
 * cutime 16, cstime 17, the start 22). Returns how many fields it read, -1 none */
static int stat_fields(const char *buf, char *comm, size_t cn, char *state, unsigned long long *f, int max)
{
    const char *a = strchr(buf, '('), *b = strrchr(buf, ')');
    if (!a || !b || b < a)
        return -1;
    size_t l = (size_t)(b - a - 1);
    if (l >= cn)
        l = cn - 1;
    memcpy(comm, a + 1, l);
    comm[l] = 0;
    const char *s = b + 1;
    while (*s == ' ')
        s++;
    *state = *s;
    if (*s)
        s++;
    int n = 0;
    while (n < max) {
        while (*s == ' ')
            s++;
        char *e;
        long long x = strtoll(s, &e, 10);       /* (some fields are negative: the priority, nice) */
        if (e == s)
            break;
        f[n++] = (unsigned long long)x;
        s = e;
    }
    return n;
}

/* how a program is shown: a script run by its interpreter ("bash FILE", "python3 FILE") by its FILE,
 * one given as code by "bash -c"; others by their own name. CMD: its command line (LEN bytes, the
 * arguments NUL-separated) */
static void script_name(const char *comm, const char *cmd, int len, char *out, size_t n)
{
    static const char *const interp[] = { "bash", "sh", "ash", "dash", "busybox", "perl", "lua", "node" };
    int is = !strncmp(comm, "python", 6);
    for (size_t i = 0; i < sizeof interp / sizeof *interp; i++)
        is |= !strcmp(comm, interp[i]);
    snprintf(out, n, "%s", comm);
    if (!is || len <= 0)
        return;
    const char *end = cmd + len, *a = cmd + strlen(cmd) + 1;     /* after the program's own name */
    for (; a < end; a += strlen(a) + 1) {
        if (!strcmp(a, "-c")) {
            snprintf(out, n, "%s -c", comm);
            return;
        }
        if (a[0] == '-' || !a[0])
            continue;
        const char *base = strrchr(a, '/');
        snprintf(out, n, "%s", base ? base + 1 : a);
        return;
    }
}

/* the process of bash or sh that runs the script MARK (an argument that is MARK or ends in /MARK), 0 none */
static int script_pid(const char *mark)
{
    char path[64], buf[2048];
    size_t ml = strlen(mark);
    DIR *d = opendir("/proc");
    struct dirent *de;
    int found = 0;
    while (!found && d && (de = readdir(d))) {
        int pid = atoi(de->d_name);
        if (pid <= 0)
            continue;
        snprintf(path, sizeof path, "/proc/%d/comm", pid);
        if (read_bytes(path, buf, sizeof buf) <= 0 || (strcmp(buf, "bash\n") && strcmp(buf, "sh\n")))
            continue;
        snprintf(path, sizeof path, "/proc/%d/cmdline", pid);
        int n = read_bytes(path, buf, sizeof buf);
        for (const char *a = buf + strlen(buf) + 1; n > 0 && a < buf + n; a += strlen(a) + 1) {
            size_t l = strlen(a);
            if (l >= ml && !strcmp(a + l - ml, mark) && (l == ml || a[l - ml - 1] == '/'))
                found = pid;
        }
    }
    if (d)
        closedir(d);
    return found;
}

/* the daemon BG_KNOWN[k]'s process number when it runs, else 0 */
static int daemon_pid(const bg_daemon *k)
{
    char buf[4096], path[64];
    if (!k->pidfile)
        return script_pid(k->mark);
    if (read_bytes(k->pidfile, buf, sizeof buf) <= 0)
        return 0;
    int pid = atoi(buf);
    if (pid <= 0)
        return 0;
    snprintf(path, sizeof path, "/proc/%d/cmdline", pid);
    int n = read_bytes(path, buf, sizeof buf);
    return n > 0 && memmem(buf, (size_t)n, k->mark, strlen(k->mark)) ? pid : 0;
}

static int by_pid(const void *a, const void *b)
{
    int x = ((const bg_proc *)a)->pid, y = ((const bg_proc *)b)->pid;
    return (x > y) - (x < y);
}

static const bg_proc *find(const bg_snap *s, int pid)
{
    bg_proc key = { .pid = pid };
    return bsearch(&key, s->p, (size_t)s->n, sizeof s->p[0], by_pid);
}

/* every process as it is now, but this program and those it started, MiSTer's main program and the
 * kernel's threads */
static void sample(bg_snap *s)
{
    int self = getpid();
    char path[80], buf[1024];
    s->n = 0;
    DIR *d = opendir("/proc");
    struct dirent *de;
    while (d && (de = readdir(d)) && s->n < BG_PROCS) {
        int pid = atoi(de->d_name);
        if (pid <= 0 || pid == self)
            continue;
        snprintf(path, sizeof path, "/proc/%d/stat", pid);
        if (read_bytes(path, buf, sizeof buf) <= 0)
            continue;
        bg_proc *p = &s->p[s->n];
        unsigned long long f[19];
        char st;
        if (stat_fields(buf, p->comm, sizeof p->comm, &st, f, 19) < 19)
            continue;
        if ((f[5] & 0x00200000ull) || pid == 2 || f[0] == 2 || f[0] == (unsigned long long)self ||
            !strcmp(p->comm, "MiSTer"))
            continue;                   /* (PF_KTHREAD: a kernel thread) */
        p->pid = pid;
        p->ppid = (int)f[0];
        p->start = f[18];
        p->ticks = f[10] + f[11];
        p->child = f[12] + f[13];
        p->run_ns = p->runs = 0;
        snprintf(path, sizeof path, "/proc/%d/task", pid);
        DIR *t = opendir(path);
        struct dirent *te;
        while (t && (te = readdir(t))) {
            int tid = atoi(te->d_name);
            unsigned long long r, w, c;
            if (tid <= 0)
                continue;
            snprintf(path, sizeof path, "/proc/%d/task/%d/schedstat", pid, tid);
            if (read_bytes(path, buf, sizeof buf) > 0 && sscanf(buf, "%llu %llu %llu", &r, &w, &c) == 3)
                p->run_ns += r, p->runs += c;
        }
        if (t)
            closedir(t);
        s->n++;
    }
    if (d)
        closedir(d);
    qsort(s->p, (size_t)s->n, sizeof s->p[0], by_pid);
    s->t = mono();
}

/* the order of the list: what a program costs a game on the same core, its time on a core and its runs
 * (each one takes the core from the game and back, about 50 microseconds on the MiSTer's ARM) */
static float cost(const bg_entry *e) { return e->cpu + e->runs * 0.005f; }

/* left at its priority during a game (pinedra_idle.py's spared): init, the system programs of its
 * KEEP_NAMES, and Pinedra's daemon (pinedrad.sh) with everything it started. MiSTer's main programs and
 * theirs are not in the samples */
static int spared(const bg_snap *s, const bg_proc *p)
{
    static const char *const keep[] = { "udevd", "systemd-udevd", "bluetoothd", "wpa_supplicant", "dhcpcd" };
    if (p->pid == 1)
        return 1;
    for (size_t i = 0; i < sizeof keep / sizeof *keep; i++)
        if (!strcmp(p->comm, keep[i]))
            return 1;
    for (int k = 0; p && k < 64; k++, p = p->ppid > 1 ? find(s, p->ppid) : NULL)
        if (!strcmp(p->comm, "pinedrad.sh"))
            return 1;
    return 0;
}

static int busiest(const void *a, const void *b)
{
    float x = cost(a), y = cost(b);
    return (x < y) - (x > y);
}

static void write_out(const bg_entry *e, int n, float window)
{
    if (!out_path)
        return;
    char tmp[300];
    snprintf(tmp, sizeof tmp, "%s.new", out_path);
    FILE *f = fopen(tmp, "w");
    if (!f)
        return;
    double up = 0;
    FILE *u = fopen("/proc/uptime", "r");
    if (u) {
        if (fscanf(u, "%lf", &up) != 1)
            up = 0;
        fclose(u);
    }
    fprintf(f, "Other programs on the processor while Pinedra Collection ran: the last %.0f s, up to %.0f s "
            "after the boot (CPU: percent of one core, the programs it waited for included; runs: times a "
            "second it got a core)\n", window, up);
    fprintf(f, "  CPU %%  runs/s      pid  program\n");
    for (int i = 0; i < n; i++)
        fprintf(f, "%7.2f %7.1f %8d  %s\n", e[i].cpu, e[i].runs, e[i].pid, e[i].name);
    if (!n)
        fprintf(f, "  (none)\n");
    for (int k = 0; k < BG_NKNOWN; k++)
        fprintf(f, "%s: %s\n", BG_KNOWN[k].name, atomic_load(&known_pid[k]) ? "running" : "not running");
    fclose(f);
    rename(tmp, out_path);
}

/* the newest sample against the oldest one within the window that has the same program: what each one
 * took since then, every program that took something (all, nall), the busiest first */
static bg_entry all[BG_PROCS];
static int nall;

/* the process PID that started at START in a sample, NULL not there */
static const bg_proc *same(const bg_snap *s, int pid, unsigned long long start)
{
    const bg_proc *q = find(s, pid);
    return q && q->start == start ? q : NULL;
}

/* A parent's child time grows by a child's whole time when it waits for the child that ended: for a long
 * running one (a daemon init takes over: init's grew by an hour of a daemon's time when that daemon was
 * stopped) that is time from long before the window. Between two samples, the time the ended children had
 * at the earlier sample (they were measured themselves) is taken off their parent's (dead_*), and init's
 * child time never counts (its children are other programs' orphans). What a script's short programs
 * took between two samples still counts as the script's */
static int dead_pp[BG_SLOTS][BG_PROCS], dead_n[BG_SLOTS];
static unsigned long long dead_t[BG_SLOTS][BG_PROCS];

static unsigned long long dead_of(int j, int pid)
{
    unsigned long long t = 0;
    for (int i = 0; i < dead_n[j]; i++)
        if (dead_pp[j][i] == pid)
            t += dead_t[j][i];
    return t;
}

static void measure(void)
{
    const bg_snap *ns = &snaps[cur];
    int order[BG_SLOTS], no = 0;        /* the samples taken, the oldest first, the newest (cur) last */
    for (int k = 1; k <= BG_SLOTS; k++)
        if (snaps[(cur + k) % BG_SLOTS].t > 0)
            order[no++] = (cur + k) % BG_SLOTS;
    double oldest = snaps[order[0]].t;
    int na = 0;
    /* the ended processes between each two samples: their parent and their time then (ticks) */
    for (int j = 0; j + 1 < no; j++) {
        const bg_snap *a = &snaps[order[j]], *z = &snaps[order[j + 1]];
        dead_n[j] = 0;
        for (int i = 0; i < a->n; i++)
            if (!same(z, a->p[i].pid, a->p[i].start)) {
                dead_pp[j][dead_n[j]] = a->p[i].ppid;
                dead_t[j][dead_n[j]++] = a->p[i].ticks + a->p[i].child;
            }
    }
    for (int i = 0; i < ns->n; i++) {
        const bg_proc *p = &ns->p[i], *b = NULL;
        double tb = 0;
        int jb = 0;
        for (int j = 0; j + 1 < no && !b; j++)          /* the oldest sample that has it */
            if ((b = same(&snaps[order[j]], p->pid, p->start)) != NULL)
                tb = snaps[order[j]].t, jb = j;
        double dt = ns->t - tb;
        if (!b || dt < 0.5)
            continue;
        double run = p->run_ns >= b->run_ns ? (double)(p->run_ns - b->run_ns) : 0;
        double tk = p->ticks >= b->ticks ? (double)(p->ticks - b->ticks) * 1e9 / hz : 0;
        /* its children's time sample by sample, less what its ended children had already (above) */
        double ch = 0;
        for (int j = jb; j + 1 < no && p->pid != 1; j++) {
            const bg_proc *x = same(&snaps[order[j]], p->pid, p->start), *y = same(&snaps[order[j + 1]], p->pid, p->start);
            if (!x || !y || y->child < x->child)
                continue;
            unsigned long long d = y->child - x->child, gone = dead_of(j, p->pid);
            ch += d > gone ? (double)(d - gone) * 1e9 / hz : 0;
        }
        float pct = (float)(((run > tk ? run : tk) + ch) / (dt * 1e9) * 100);
        float rs = p->runs >= b->runs ? (float)((p->runs - b->runs) / dt) : 0;
        if (pct < 0.05f && rs < 0.5f)
            continue;
        bg_entry *e = &all[na++];
        e->cpu = pct, e->runs = rs, e->pid = p->pid, e->known = -1, e->spared = spared(ns, p);
    }
    qsort(all, (size_t)na, sizeof all[0], busiest);
    nall = na;
    if (na > BG_LIST)
        na = BG_LIST;
    for (int i = 0; i < na; i++) {
        bg_entry *e = &all[i];
        for (int k = 0; k < BG_NKNOWN; k++)
            if (atomic_load(&known_pid[k]) == e->pid)
                e->known = k;
        if (e->known >= 0) {
            snprintf(e->name, sizeof e->name, "%s", BG_KNOWN[e->known].name);
            continue;
        }
        char path[64], cmd[2048];
        snprintf(path, sizeof path, "/proc/%d/cmdline", e->pid);
        script_name(find(ns, e->pid)->comm, cmd, read_bytes(path, cmd, sizeof cmd), e->name, sizeof e->name);
    }
    float window = (float)(ns->t - oldest);
    pthread_mutex_lock(&mx);
    memcpy(list, all, (size_t)na * sizeof *list);
    nlist = na;
    list_window = window;
    pthread_mutex_unlock(&mx);
    write_out(all, na, window);
}

static void *bg_thread(void *arg)
{
    (void)arg;
    /* after Collection's own drawing: its reading of /proc takes a few milliseconds every 2 s */
    setpriority(PRIO_PROCESS, (id_t)syscall(SYS_gettid), 10);
    for (;;) {
        for (int k = 0; k < BG_NKNOWN; k++)
            atomic_store(&known_pid[k], daemon_pid(&BG_KNOWN[k]));
        int next = (cur + 1) % BG_SLOTS;
        sample(&snaps[next]);
        cur = next;
        measure();
        struct timespec ts = { BG_STEP, 0 };
        nanosleep(&ts, NULL);
    }
    return NULL;
}

void bg_start(const char *out)
{
    static int started;
    if (started)
        return;
    snaps = calloc(BG_SLOTS, sizeof *snaps);
    if (!snaps)
        return;
    started = 1;
    out_path = out;
    long h = sysconf(_SC_CLK_TCK);
    if (h > 0)
        hz = h;
    pthread_t th;
    if (pthread_create(&th, NULL, bg_thread, NULL) == 0)
        pthread_detach(th);
}

int bg_result(bg_entry *e, int max, float *window)
{
    pthread_mutex_lock(&mx);
    int n = nlist < max ? nlist : max;
    memcpy(e, list, (size_t)n * sizeof *e);
    if (window)
        *window = list_window;
    pthread_mutex_unlock(&mx);
    return n;
}

int bg_known_pid(int k)
{
    return k >= 0 && k < BG_NKNOWN ? atomic_load(&known_pid[k]) : 0;
}
