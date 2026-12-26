#define _GNU_SOURCE
#include <stdio.h>
#include <stdlib.h>
#include <signal.h>
#include <stdint.h>
#include <string.h>
#include <ucontext.h>
#include <unistd.h>

static void crash(int sig, siginfo_t *si, void *ptr)
{
    mcontext_t *ctx = &((ucontext_t *)ptr)->uc_mcontext;
    dprintf(2, "signal %d at %p pc=%08lx lr=%08lx\n", sig, si->si_addr, ctx->arm_pc, ctx->arm_lr);
    _exit(128+sig);
}

void prepare_host(void)
{
    setbuf(stdout, NULL);
    struct sigaction action = {.sa_sigaction=crash, .sa_flags=SA_SIGINFO};
    sigaction(SIGSEGV, &action, NULL);
    sigaction(SIGBUS, &action, NULL);
    sigaction(SIGFPE, &action, NULL);
}

void _assert(char *expr, char *file, unsigned line)
{
    fprintf(stderr, "%s:%u %s caller=%p\n", file, line, expr, __builtin_return_address(0));
    exit(4);
}

typedef struct {
    char path[128];
    const uint8_t *bytes;
    size_t size;
} Asset;
static Asset files[1024];
static int count;

void register_asset(const char *path, const uint8_t *bytes, size_t size)
{
    if (count+1 >= 1024 || strlen(path) >= sizeof(files[0].path))
        abort();

    Asset *f = &files[++count];
    strcpy(f->path, path);
    f->bytes = bytes;
    f->size = size;
}

int find_asset(const char *name)
{
    for (int i=1;i<=count;i++)
        if (!strcasecmp(name,files[i].path)) return i;
    return 0;
}

unsigned asset_size(const char *name)
{
    unsigned n = files[find_asset(name)].size;
    if (!n) printf("asset missing: %s\n",name);
    return n;
}

int read_asset(int id, unsigned off, unsigned n, void *dst)
{
    if (id<=0 || id>count || off>files[id].size || n>files[id].size-off) {
        fprintf(stderr,"bad resource read id=%d offset=%u size=%u\n",id,off,n);
        exit(3);
    }
    memcpy(dst,files[id].bytes+off,n);
    return 0;
}

const uint8_t *asset_data(const char *name)
{
    return files[find_asset(name)].bytes;
}
