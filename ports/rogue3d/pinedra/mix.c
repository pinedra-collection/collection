#include "rs3d_decls.h"

extern const byte *asset_data(const char *name);
extern uint asset_size(const char *name);
extern void lock_mix(void);
extern void unlock_mix(void);

enum { RATE=48000, VOICES=24, LINES=2, PHASE=65536 };
typedef struct {
    const short *pcm;
    uint samples,rate,loop;
} Sample;

typedef struct {
    Sample sample;
    uint handle,index,phase,step;
    int left,right;
    SND_EMITTER *source;
} Voice;

static Voice voices[VOICES+LINES];
static Sample effects[256];
static uint serial,started,spoken,peak,periods;
static int installed;

static uint read32(const byte *p)
{
    return p[0]|(p[1]<<8)|(p[2]<<16)|((uint)p[3]<<24);
}

void load_effects(void)
{
    const byte *dir=asset_data("sound/sdir_snd");
    const byte *bank=asset_data("sound/samp_snd");
    const byte *proj=asset_data("sound/proj_snd");
    const byte *pool=asset_data("sound/pool_snd");
    uint size=asset_size("sound/samp_snd");
    Sample samples[512]={0};
    ushort macros[512]={0};

    if (!dir || !bank || !proj || !pool || asset_size("sound/sdir_snd")!=4300 ||
        asset_size("sound/proj_snd")!=47956 || asset_size("sound/pool_snd")!=37392)
        return;

    for (int i=0;i<4296;i+=24) {
        uint id=read32(dir+i), off=read32(dir+i+4);
        uint n=read32(dir+i+12),loop=read32(dir+i+20);
        uint rate=read32(dir+i+8)&65535;
        if (id<512 && off<size && n && n<=(size-off)/2 && rate>0 && rate<=RATE)
            samples[id]=(Sample){(const short*)(bank+off),n,rate,loop<n ? loop : 0};
    }

    // Group 36 uses the first sample-start instruction in each effect macro.
    uint end=read32(pool+4);
    for (uint i=16;end<=37392 && i+8<=end;) {
        uint len=read32(pool+i),id=read32(pool+i+4);
        if (len<8 || len>end-i)
            break;

        for (uint j=i+8;j+8<=i+len;j+=8) {
            if (pool[j]==16 && id<512) {
                macros[id]=read32(pool+j)>>8;
                break;
            }
        }
        i+=len;
    }

    uint count=0;
    if (read32(proj+28)!=0x1fc || read32(proj)!=0x8ec)
        return;

    for (uint i=0x208;i+12<=0x8ec;i+=12) {
        uint id=read32(proj+i)&65535,macro=read32(proj+i)>>16;
        if (id<256 && macro<512 && macros[macro]<512) {
            effects[id]=samples[macros[macro]];
            count+=effects[id].pcm!=NULL;
        }
    }

    installed=count>0;
    printf("audio bank %u effects\n",count);
}

static void gain(Voice *v,int vol,int pan)
{
    if (vol>127)
        vol=127;
    if (pan>127)
        pan=127;
    v->left=vol*(pan>64 ? 128-pan : 64);
    v->right=vol*(pan<64 ? pan : 64);
}

static uint play(Voice *v,Sample s,int vol,int pan,SND_EMITTER *source)
{
    *v=(Voice){.sample=s,.handle=++serial,.step=s.rate*PHASE/RATE,.source=source};
    gain(v,vol,pan);
    return v->handle;
}

static Voice *lookup(uint id)
{
    if (id && id!=~0u)
        for (int i=0;i<VOICES+LINES;i++)
            if (voices[i].handle==id)
                return voices+i;
    return NULL;
}

static int limit_sample(int x)
{
    int mag=x<0 ? -x : x;
    if (mag<24576)
        return x;

    int out=32767-67100672/(mag-16384);
    return x<0 ? -out : out;
}

void mix_audio(short *out,int frames)
{
    int sums[512*2];
    periods++;
    while (frames>0) {
        int n=frames>512 ? 512 : frames;
        memset(sums,0,2*n*sizeof(int));

        for (int i=0;i<VOICES+LINES;i++) {
            Voice *v=voices+i;
            if (!v->handle)
                continue;
            const short *data=v->sample.pcm;
            for (int k=0;k<n;k++) {
                uint p=v->index;
                int a=data[p];
                int b=p+1<v->sample.samples ? data[p+1] : a;
                int x=a+(((b-a)*(int)(v->phase>>1))>>15);
                sums[2*k]+=x*v->left>>14;
                sums[2*k+1]+=x*v->right>>14;
                v->phase+=v->step;
                v->index+=v->phase>>16;
                v->phase&=65535;
                if (v->index>=v->sample.samples) {
                    if (!v->sample.loop) {
                        v->handle=0;
                        break;
                    }
                    v->index-=v->sample.loop;
                }
            }
        }

        for (int i=0;i<n*2;i++) {
            int value=limit_sample(sums[i]);
            *out++=value;
            uint level=value<0 ? -value : value;
            if (level>peak)
                peak=level;
        }
        frames-=n;
    }
}

void sound_stats(void)
{
    lock_mix();
    uint high=peak, calls=periods;
    peak=0;
    unlock_mix();
    printf("audio callbacks %u peak %u effects %u radio %u\n",calls,high,started,spoken);
}

static int spatial(float *pos,float range,int hi,int lo,int *pan)
{
    float *p=players[0].craft.matrix.pos;
    float *rot=players[0].craft.matrix.rot;
    float x=pos[0]-p[0],y=pos[1]-p[1],z=pos[2]-p[2];
    float d=sqrt(x*x+y*y+z*z);
    *pan=64+(int)(48*(x*rot[0]+y*rot[3]+z*rot[6])/(1+d));
    return range>0 && d<range ? hi+(lo-hi)*d/range : lo;
}

static uint effect(ushort id,int vol,int pan,SND_EMITTER *em)
{
    if (id>=256 || !effects[id].pcm || (!vol && !em))
        return ~0u;

    lock_mix();
    Voice *v=NULL;
    for (int i=0;i<VOICES;i++) {
        Voice *q=voices+i;
        if (!q->handle || (em && q->source==em)) {
            v=q;
            break;
        }
        if (!q->source && (!v || q->handle<v->handle))
            v=q;
    }
    uint result=~0u;
    if (v) {
        Sample sample=effects[id];
        if (!em)
            sample.loop=0;
        result=play(v,sample,vol*2/3,pan,em);
        started++;
    }
    unlock_mix();
    return result;
}

uint sndFXStart(ushort id,byte vol,byte pan) { return effect(id,vol,pan,NULL); }
bool sndIsInstalled(void) { return installed; }

uint sndAddEmitter(SND_EMITTER *em,float *pos,float *dir,float range,float dist,uint flags,ushort id,uchar hi,uchar lo)
{
    int pan=64;
    int vol=spatial(pos,range,hi,lo,&pan);
    uint vid=effect(id,vol,pan,em);
    if (em) {
        em->vid=vid;
        em->max_dis=range;
        em->minvol=lo;
        em->fxid=id;
    }
    return vid;
}

uint sndAddEmitterEx(SND_EMITTER *em,float *pos,float *dir,float range,float dist,uint flags,ushort id,ushort group,uchar hi,uchar lo)
{
    return sndAddEmitter(em,pos,dir,range,dist,flags,id,hi,lo);
}

uchar sndUpdateEmitter(SND_EMITTER *em,float *pos,float *dir,uchar hi)
{
    int pan=64;
    int vol=spatial(pos,em->max_dis,hi,em->minvol,&pan);
    lock_mix();
    Voice *v=lookup(em->vid);
    if (v)
        gain(v,vol*2/3,pan);
    unlock_mix();
    return v!=NULL;
}

int sndFXPitchBend(uint vid,ushort pb)
{
    lock_mix();
    Voice *v=lookup(vid);
    if (v)
        v->step=v->sample.rate*(PHASE/48000.f)*(.75f+pb/32768.f);
    unlock_mix();
    return v!=NULL;
}

int sndFXVolume(uint vid,byte vol)
{
    return stream_set_mix(vid,vol,64,0,0);
}

bool sndCheckEmitter(SND_EMITTER *em) { return em && stream_is_busy(em->vid); }
bool sndRemoveEmitter(SND_EMITTER *em) { return em && stream_stop(em->vid); }
uint sndEmitterVoiceID(SND_EMITTER *em) { return sndCheckEmitter(em) ? em->vid : ~0u; }

static byte *speech;
static uint speech_size;
void stream_init(void) {}
void stream_exit(void) { speech=NULL; }
bool stream_set_package(void *package,int thread_id)
{
    speech=package;
    speech_size=asset_size("speech");
    return speech && speech_size==3265508;
}

uint stream_start(uint sample,uint frq,byte prio,byte vol,byte pan,byte span,byte fxvol)
{
    static short pcm[LINES][1400*160];
    static stream_decoder dec;
    if (!speech || sample>=546)
        return ~0u;

    uint off=__builtin_bswap32(read32(speech+4+4*sample))&0xffffff;
    if (off>speech_size-1024)
        return ~0u;

    byte *src=speech+off;
    uint blocks=src[4]*256+src[5], rate=src[6]*256+src[7];
    uint words=__builtin_bswap32(read32(src+8))&0xffffff;
    if (!blocks || blocks>=1400 || !rate || words>(speech_size-off)/4)
        return ~0u;

    lock_mix();
    int slot=voices[VOICES].handle ? 1 : 0;
    Voice *v=voices+VOICES+slot;
    v->handle=0;
    unlock_mix();

    stream_decoder_init(&dec,src,pcm[slot],(blocks+1)*160);
    for (uint i=0;i<blocks+32 && dec.decode_pos<blocks*160;i++)
        stream_decoder_update(&dec);

    if (dec.decode_pos<blocks*160)
        return ~0u;

    lock_mix();
    uint handle=play(v,(Sample){pcm[slot],blocks*160,rate,0},vol,pan,NULL);
    spoken++;
    unlock_mix();
    return handle;
}

bool stream_stop(uint id)
{
    lock_mix();
    Voice *v=lookup(id);
    if (v)
        v->handle=0;
    unlock_mix();
    return v!=NULL;
}

bool stream_is_busy(uint id)
{
    lock_mix();
    int busy=lookup(id)!=NULL;
    unlock_mix();
    return busy;
}

bool stream_set_mix(uint id,byte vol,byte pan,byte span,byte fx)
{
    lock_mix();
    Voice *v=lookup(id);
    if (v)
        gain(v,vol,pan);
    unlock_mix();
    return v!=NULL;
}

float stream_get_time(uint id,float *duration)
{
    lock_mix();
    Voice *v=lookup(id);
    float elapsed=v ? (float)v->index/v->sample.rate : 0;
    if (duration)
        *duration=v ? (float)v->sample.samples/v->sample.rate : 0;
    unlock_mix();
    return elapsed;
}
