// Fixed-function DOS flight. Keep the engine's object poses, lighting,
// visibility, palette, cockpit masks and sprite pass. Reproject mesh vertices
// from eye space before integer VGA rounding and draw them at output resolution.
#include "gl98.h"
#include "effects.h"
#include "xw_remaster/dos_mesh_internal.h"
#include "xw_remaster/render_math.h"
#include "xw/render/flight_view.h"
#include "xw_dos94/render/display.h"
#include "xw_dos94/render/trace2.h"
#include "xw_runtime/storage/dos94_assets.h"
#include <pinedra_gl.h>
#include <string.h>
#include <stdio.h>
#include <stdlib.h>
#include <math.h>

typedef struct { float position[4]; AeronPaletteEntry color; } Point;
typedef struct { uint8_t material; bool smooth; } Face;
enum { CAP = 49152 };
static Point points[CAP];
static uint8_t indices[CAP];
static Face faces[128][256];
// Only clear the face rows actually used by this sweep.
static bool face_row[128];
// The sweep classifies visible runs. Only fallback runs, stars and explicit
// VGA writes can put pixels in the flight aperture. Never scan it for changes.
enum { PANEL, SKY, MESH, LEGACY, HUD_ON_MESH };
enum { W=320, H=200, WORDS=W*H/32, TW=16, TH=4 };
static uint8_t covered[W*H], original[W*H];
static uint32_t transient[WORDS], marks[WORDS], dirty[H/TH];
static unsigned used;
static int collecting, ready, rebuild=1, fresh;
int dos_fast_visibility;
unsigned dos_sky_rows, dos_simple_rows, dos_ordered_rows;
static uint64_t sweep_us;
#ifdef XW_CAPTURE
static int reference;
#endif
void dos_visibility_report(void)
{
    unsigned total=dos_sky_rows+dos_simple_rows+dos_ordered_rows;
    if (total)
        fprintf(stderr,"DOS visibility: %u sky, %u simple, %u ordered rows, %llu us total\n",
                dos_sky_rows,dos_simple_rows,dos_ordered_rows,(unsigned long long)sweep_us);
    dos_sky_rows=dos_simple_rows=dos_ordered_rows=0;
    sweep_us=0;
}
static uint8_t background;
static Dos94Display *owner;
static XwLayoutTransform layout;

// Classic and the in-game BMP writer can request the indexed image even
// while paused. Save span arguments, not a second rasterized hull.
typedef struct {
    uint16_t row,start,end,left,right;
    uint8_t material,lo,hi,smooth;
} Deferred;
static Deferred deferred[DOS94_SPAN_RUN_CAPACITY];
static unsigned saved_count;
static int defer_shade, pending;
void dos_skip_span(unsigned length);

void __real_Dos94_XTRANS2_outputGouraudSpan(uint16_t,uint16_t,uint16_t,uint8_t,
                                           uint16_t,uint8_t,uint16_t,uint8_t);
void __wrap_Dos94_XTRANS2_outputGouraudSpan(uint16_t row,uint16_t start,uint16_t end,uint8_t material,
                                           uint16_t left,uint8_t lo,uint16_t right,uint8_t hi)
{
    if (!defer_shade) {
        __real_Dos94_XTRANS2_outputGouraudSpan(row,start,end,material,left,lo,right,hi);
        return;
    }
    defer_shade=0;
    deferred[saved_count++]=(Deferred){row,start,end,left,right,material,lo,hi,1};
    dos_skip_span(end-start);
}

static void materialize(void)
{
    if (!ready || !saved_count || !owner || owner!=Dos94_display) return;
    // Replay the original shading function against scratch storage. It
    // consumes span runs, so keep its run cache separate from the live one.
    Dos94Display *temp=calloc(1,sizeof *temp);
    if (!temp) { fprintf(stderr,"DOS readback allocation failed\n"); return; }
    memcpy(temp->raster.materialColors,owner->raster.materialColors,sizeof temp->raster.materialColors);
    Dos94_display=temp;
    for (unsigned j=0;j<saved_count;j++) {
        Deferred s=deferred[j];
        unsigned a=g_flightVpBaseOffset+W*s.row+s.start;
        if (a+s.end-s.start>W*H) continue;
        if (s.smooth)
            __real_Dos94_XTRANS2_outputGouraudSpan(s.row,s.start,s.end,s.material,s.left,s.lo,s.right,s.hi);
        else memset(temp->screen+a,s.material,s.end-s.start);
        for (unsigned i=a;i<a+s.end-s.start;i++) {
            if (covered[i]==HUD_ON_MESH && owner->screen[i]!=original[i]) continue;
            owner->published[i]=owner->screen[i]=temp->screen[i];
            covered[i]=MESH;
        }
    }
    Dos94_display=owner;
    free(temp);
    saved_count=0;
}

void __real_FlightScreenshot_Capture(void);
void __wrap_FlightScreenshot_Capture(void)
{
    materialize();
    __real_FlightScreenshot_Capture();
}

void dos_hd_classic(void)
{
    materialize();
    rebuild=1;
    ready=0;
    if (Dos94_display) Dos94_display->fullUpdate=true;
}

// The sweep and VGA callbacks are the only writers in a Modern frame.
// Classic and the first frame of a scene keep the engine's publication path.
int dos_hd_changed(void)
{
    if (!ready || owner!=Dos94_display) return -1;
    int changed=fresh || pending;
    pending=0;
    return changed;
}

static void mark(uint32_t *bits, unsigned offset)
{
    bits[offset>>5] |= 1u<<(offset&31);
}

void dos_hd_write(unsigned at, unsigned color)
{
    Dos94Display *d=Dos94_display;
    if (gl98_modern && owner==d && (ready || !rebuild)) {
        pending=1;
        if (covered[at]==PANEL) {
            if (d->screen[at]!=color)
                dirty[at/(W*TH)] |= 1u<<((at%W)/TW);
        } else {
            if (covered[at]==MESH && ready) {
                original[at]=d->screen[at];
                covered[at]=HUD_ON_MESH;
            }
            mark(marks,at);
        }
    }
    d->screen[at]=color;
}

int dos_hd_occluded(unsigned at)
{
#ifdef XW_CAPTURE
    if (reference) return 0;
#endif
    return collecting && covered[at]==MESH;
}

void __real_Dos94Display_Free(void);
void __wrap_Dos94Display_Free(void)
{
    ready=collecting=0;
    owner=NULL;
    rebuild=1;
    __real_Dos94Display_Free();
}

void __real_Dos94_Xw_updatescreen(void);
void __wrap_Dos94_Xw_updatescreen(void)
{
    static unsigned revision;
    if (owner!=Dos94_display || !gl98_modern || !owner || !owner->generation ||
        owner->viewportGeneration!=revision || owner->fullUpdate) rebuild=1;
    owner = Dos94_display;
    if (owner) revision=owner->viewportGeneration;
    saved_count=defer_shade=0;
    ready = used = 0;
    collecting = gl98_modern && owner && owner->ready;
    if (collecting) {
        XwRenderMath_Layout(W,H,gl98_width,gl98_height,&layout);
        memset(face_row, 0, sizeof face_row);
        memset(covered, 0, sizeof covered);
        memset(transient,0,sizeof transient);
        if (rebuild) memset(marks,0,sizeof marks);
    }
    __real_Dos94_Xw_updatescreen();
    collecting = 0;
}

void __real_Dos94_TRACE2_drawface(Dos94MeshProjection *, Dos94Lighting *, const Dos94FaceView *,
                                  Dos94RasterObject *, uint8_t);
void __wrap_Dos94_TRACE2_drawface(Dos94MeshProjection *p, Dos94Lighting *light, const Dos94FaceView *face,
                                  Dos94RasterObject *obj, uint8_t id)
{
    __real_Dos94_TRACE2_drawface(p, light, face, obj, id);
    if (!collecting || p->failed) return;
    unsigned n = face->vertexCount;
    const uint8_t *stream = Dos94Assets_Data(face->stream);
    if (!stream || n < 3 || n > 128 || face->stream.size < 2*n+2 || used+3*(n-2)>CAP) return;
    unsigned slot = obj-owner->raster.objects;
    if (slot>=128) return;
    uint8_t material = obj->material[id];
    bool smooth = obj->gouraud[id];
    if (!material || (smooth && material>39)) return;
    Point poly[128];
    uint8_t colors[128];
    float uv[128][2];
    for (unsigned i=0; i<n; ++i) {
        unsigned v = stream[1+2*i];
        if (v>=p->mesh.vertexCount) return;
        Dos94EyePoint eye = p->eyeVertices[v];
        // Near-plane crossings are retained by the clipped legacy pass.
        if (eye.z<=0) return;
        float z = eye.z, focal = 256.f/z;
        float x = g_flightVpX+g_flightVpCenterX + eye.x*focal;
        float y = g_flightVpY+g_flightVpCenterY+g_projOffsetY + eye.y*(focal*(0xE8BA/65536.f));
        if (fabsf(x)>2048 || fabsf(y)>2048) return;
        XwRenderMath_LayoutPoint(&layout,.5f,.5f,x,y,&uv[i][0],&uv[i][1]);
        poly[i] = (Point){{uv[i][0],uv[i][1],z/(z+32768.f),1.f},{0}};
        colors[i] = material;
        if (smooth) {
            unsigned shade = 15-(((uint16_t)light->vertexLight[v]>>11)&15);
            colors[i] = owner->raster.materialColors[16*(material-1)+shade];
        }
    }
    // OpenXW Modern preserves concavities and winding. The largest DOS
    // vertex list fits entirely in this scratch array, with no heap traffic.
    uint32_t tri[3*(128-2)];
    XwDosMeshBuild build={.indices=tri,.index_capacity=sizeof tri/sizeof tri[0]};
    if (!XwDosMesh_Triangulate(uv,n,0,&build) || !build.index_count) return;
    if(fx_enabled(FX_EXHAUST) && colors[0]>=244 && colors[0]<=246) {
        float x=0,y=0,z=0;
        for(unsigned i=0;i<n;i++) {
            x+=uv[i][0]; y+=uv[i][1]; z+=poly[i].position[2];
        }
        x/=n; y/=n;
        fx_exhaust(x,y,z/n,hypotf(uv[0][0]-x,uv[0][1]-y)*2.5f,colors[0]);
    }
    if (!face_row[slot]) {
        memset(faces[slot], 0, sizeof faces[slot]);
        face_row[slot]=true;
    }
    faces[slot][id]=(Face){material,smooth};
    for (unsigned j=0; j<build.index_count; ++j) {
        points[used] = poly[tri[j]];
        indices[used++] = colors[tri[j]];
    }
}

int dos_hd_span(unsigned row, unsigned start, unsigned end, unsigned current, unsigned id)
{
    defer_shade=0;
    if (!collecting || start>=end || end>g_flightVpWidth || row>=g_flightVpHeight) return 0;
    unsigned offset=g_flightVpBaseOffset+row*W+start, n=end-start;
    if (offset+n>sizeof covered) return 0;
    int kind=current ? LEGACY : SKY;
    if (current && current<128 && id<256 && saved_count<DOS94_SPAN_RUN_CAPACITY) {
        Dos94RasterObject *obj=owner->raster.objectById[current];
        if (obj && face_row[obj-owner->raster.objects]) {
            const Face *f=&faces[obj-owner->raster.objects][id];
            // Markings temporarily substitute a material during the sweep.
            if (f->material && f->material==obj->material[id] && f->smooth==obj->gouraud[id]) {
                kind=MESH;
                if (f->smooth) defer_shade=1;
                else deferred[saved_count++]=(Deferred){.row=row,.start=start,.end=end,.material=f->material};
            }
        }
    }
    memset(covered+offset,kind,n);
    if (kind==LEGACY) {
        while (n) {
            unsigned bit=offset&31, take=32-bit;
            if (take>n) take=n;
            transient[offset>>5] |= (UINT32_MAX>>(32-take))<<bit;
            offset+=take;
            n-=take;
        }
    }
#ifdef XW_CAPTURE
    // Reference mode writes the original indexed hull for readback tests.
    if (kind==MESH && reference) {
        saved_count=defer_shade=0;
        return 0;
    }
#endif
    return kind==MESH && !defer_shade;
}

void __real_Dos94_XTRANS2_drawxtrans(void);
void __wrap_Dos94_XTRANS2_drawxtrans(void)
{
    dos_fast_visibility=collecting;
#ifdef XW_CAPTURE
    reference=getenv("XW_DOS_REFERENCE")!=NULL;
    if (reference || getenv("XW_DOS_ORDERED")) dos_fast_visibility=0;
#endif
    uint64_t stamp=Aeron_NowUs();
    __real_Dos94_XTRANS2_drawxtrans();
    sweep_us+=Aeron_NowUs()-stamp;
    dos_fast_visibility=0;
    if (!collecting) return;
    background=owner->raster.backgroundColor;
    fresh=ready=1;
}

// The cockpit texture contains transparent holes throughout the aperture.
// Its palette is stable except for fades and the cycling engine colors.
static uint32_t base[W*H], filtered[W*H];
static AeronPaletteEntry last_palette[256];
static uint8_t panel_colors[256];
static int smoothed;
#ifdef XW_CAPTURE
static uint32_t uploaded[W*H];
#endif

static uint32_t rgba(const AeronPaletteEntry *p)
{
    uint32_t c;
    memcpy(&c,p,4);
    return c;
}

static uint32_t panel_color(const AeronPixelFrameView *frame, unsigned at)
{
    if (covered[at]) return 0;
    unsigned index=((const uint8_t *)frame->pixels)[at];
    panel_colors[index]=1;
    uint32_t color=rgba(frame->palette+index);
    return smoothed && color==base[at] ? filtered[at] : color;
}

static void panel_update(const AeronPixelFrameView *frame, uint32_t *scratch)
{
    int smooth=fx_enabled(FX_SMOOTH);
    if (smoothed!=smooth) rebuild=1;
    if (rebuild || memcmp(last_palette,frame->palette,sizeof last_palette)) {
        for (unsigned i=0;!rebuild && i<256;i++)
            if (panel_colors[i] && rgba(last_palette+i)!=rgba(frame->palette+i)) rebuild=1;
        memcpy(last_palette,frame->palette,sizeof last_palette);
    }
    if (rebuild) {
        memset(panel_colors,0,sizeof panel_colors);
        smoothed=0;
        for (unsigned i=0;i<W*H;i++) base[i]=panel_color(frame,i);
        memcpy(filtered,base,sizeof base);
        if (smooth) fx_smooth(filtered,W,H);
        smoothed=smooth;
        gl98_dos_upload(filtered,0,0,W,H);
#ifdef XW_CAPTURE
        memcpy(uploaded,filtered,sizeof uploaded);
#endif
        memset(dirty,0,sizeof dirty);
        rebuild=0;
        return;
    }
    for (unsigned row=0;row<H/TH;row++) while (dirty[row]) {
        unsigned left=__builtin_ctz(dirty[row]);
        unsigned width=__builtin_ctz(~(dirty[row]>>left));
        uint32_t bits=((1u<<width)-1)<<left;
        unsigned bottom=row;
        while (bottom<H/TH && (dirty[bottom]&bits)==bits) dirty[bottom++]&=~bits;
        unsigned x=left*TW, y=row*TH, w=width*TW, h=(bottom-row)*TH;
        for (unsigned j=0;j<h;j++) {
            unsigned at=(y+j)*W+x;
            for (unsigned k=0;k<w;k++) scratch[j*w+k]=panel_color(frame,at+k);
#ifdef XW_CAPTURE
            memcpy(uploaded+at,scratch+j*w,w*4);
#endif
        }
        gl98_dos_upload(scratch,x,y,w,h);
    }
}

// One batch for transient VGA elements. Merge horizontal runs and use
// integer output edges matching the 320x200 nearest-neighbour sampling.
enum { RUNS=768 };
static Point sprites[RUNS*6];
static unsigned runs;
static void flush_runs(void)
{
    if (!runs) return;
    glVertexPointer(4,GL_FLOAT,sizeof(Point),sprites->position);
    glColorPointer(4,GL_UNSIGNED_BYTE,sizeof(Point),&sprites->color);
    glDrawArrays(GL_TRIANGLES,0,runs*6);
    runs=0;
}
static void emit_run(unsigned at, unsigned n, AeronPaletteEntry color)
{
    Point *p=sprites+6*runs++;
    unsigned row=at/W;
    float x=((at%W)*gl98_width+W/2)/W, right=((at%W+n)*gl98_width+W/2)/W;
    float y=(row*gl98_height+H/2)/H, bottom=((row+1)*gl98_height+H/2)/H;
    p[0]=(Point){{x,y,0,1},color};
    p[1]=p[3]=(Point){{right,y,0,1},color};
    p[2]=p[4]=(Point){{x,bottom,0,1},color};
    p[5]=(Point){{right,bottom,0,1},color};
}

static int visible(unsigned at, uint8_t c)
{
    switch (covered[at]) {
    case LEGACY: return 1;
    case SKY: return c!=background;
    case HUD_ON_MESH: return c!=original[at];
    default: return 0;
    }
}

// Dense markings and clipped geometry can require thousands of short runs.
// Bound vertex traffic by switching only that layer to a transparent bitmap.
static void draw_dense(const AeronPixelFrameView *frame, uint32_t *scratch, AeronRectI rect)
{
    const uint8_t *src=frame->pixels;
    memset(scratch,0,W*H*sizeof *scratch);
    for (unsigned i=0;i<WORDS;i++) {
        for (uint32_t active=transient[i]|marks[i];active;active&=active-1) {
            unsigned at=32*i+__builtin_ctz(active);
            if (visible(at,src[at])) scratch[at]=rgba(frame->palette+src[at]);
        }
    }
    glEnable(GL_TEXTURE_2D);
    gl98_dos_dense(scratch,rect);
}

static void draw_foreground(const AeronPixelFrameView *frame, uint32_t *scratch, AeronRectI rect)
{
    const uint8_t *src=frame->pixels;
#ifdef XW_CAPTURE
    static uint32_t composed[W*H];
    memcpy(composed,uploaded,sizeof composed);
#endif
    glDisable(GL_DEPTH_TEST);
    glDepthMask(GL_FALSE);
    glDisable(GL_ALPHA_TEST);
    glDisable(GL_TEXTURE_2D);
    glDisable(GL_BLEND);
    glDisableClientState(GL_TEXTURE_COORD_ARRAY);
    glEnableClientState(GL_VERTEX_ARRAY);
    glEnableClientState(GL_COLOR_ARRAY);
    unsigned limit=RUNS;
#ifdef XW_CAPTURE
    if (getenv("XW_DOS_DENSE")) limit=0;
#endif
    for (unsigned i=0;i<WORDS;i++) {
        uint32_t active=transient[i]|marks[i];
        while (active) {
            unsigned bit=__builtin_ctz(active), at=32*i+bit;
            uint8_t c=src[at];
            if (!visible(at,c)) {
                marks[i]&=~(1u<<bit);
                active&=active-1;
                continue;
            }
            unsigned n=1;
            while (bit+n<32 && (active&(1u<<(bit+n))) && src[at+n]==c && visible(at+n,c)) ++n;
            if (runs==limit) {
                runs=0;
                draw_dense(frame,scratch,rect);
                return;
            }
            emit_run(at,n,frame->palette[c]);
#ifdef XW_CAPTURE
            for (unsigned j=0;j<n;j++) composed[at+j]=rgba(frame->palette+c);
#endif
            active&=~((UINT32_MAX>>(32-n))<<bit);
        }
    }
    flush_runs();
    glEnable(GL_TEXTURE_2D);
#ifdef XW_CAPTURE
    // Exhaustive checks belong only to the offline ARM capture build.
    for (unsigned i=0;i<W*H;i++) {
        uint32_t expected=visible(i,src[i]) ? rgba(frame->palette+src[i]) : panel_color(frame,i);
        if (expected!=composed[i]) {
            fprintf(stderr,"DOS missing event %u,%u kind %d color %u expected %08x got %08x\n",
                    i%W,i/W,covered[i],src[i],expected,composed[i]);
            exit(1);
        }
    }
#endif
}

int dos_hd_draw(const AeronPixelLayerDesc *layer, uint32_t *scratch, unsigned *triangles)
{
    const AeronPixelFrameView *frame=&layer->frame;
    if (!ready || !Dos94_display || owner!=Dos94_display || frame->pixels!=owner->published) return 0;
    const uint8_t *src=frame->pixels;
    const AeronPaletteEntry *palette=frame->palette;
    uint64_t stamp=Aeron_NowUs();
    ++gl98_cockpits;
    panel_update(frame,scratch);
    gl98_times[4]+=Aeron_NowUs()-stamp;
    const Dos94Sky *sky=&owner->sky;
    const int halos=fx_enabled(FX_STARS);
    for(unsigned i=0;i<sky->previousCount;i++) {
        unsigned at=sky->previous[i];
        if(at>=64000 || !covered[at] || src[at]<248) continue;
        mark(transient,at);
        if(halos)
            fx_star((at%W+.5f)*gl98_width/W,(at/W+.5f)*gl98_height/H,palette[src[at]].g);
    }
    for (unsigned i=0; i<used; ++i) points[i].color=palette[indices[i]];
    if(fx_enabled(FX_LIGHTS) || fx_enabled(FX_SPECULAR)) {
        for(unsigned i=0;i<used;i+=3) {
            Point *a=points+i;
            fx_shade(a[0].position,a[1].position,a[2].position,
                (uint8_t *)&a[0].color,(uint8_t *)&a[1].color,(uint8_t *)&a[2].color,1);
        }
    }
    AeronPaletteEntry bg=palette[background];
    glClearColor(bg.r/255.f,bg.g/255.f,bg.b/255.f,1.f);
    glDepthMask(GL_TRUE);
    glClearDepthf(1);
    glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);
    fx_sky();
    glDepthMask(GL_TRUE);
    glDisable(GL_TEXTURE_2D);
    glDisable(GL_ALPHA_TEST);
    glDisable(GL_BLEND);
    glEnable(GL_DEPTH_TEST);
    glDepthFunc(GL_LEQUAL);
    glDisableClientState(GL_TEXTURE_COORD_ARRAY);
    glEnableClientState(GL_VERTEX_ARRAY);
    glEnableClientState(GL_COLOR_ARRAY);
    glVertexPointer(4, GL_FLOAT, sizeof(Point), points->position);
    glColorPointer(4, GL_UNSIGNED_BYTE, sizeof(Point), &points->color);
    if(used) glDrawArrays(GL_TRIANGLES, 0, used);
    fx_draw_glows(1);
    fx_draw_lasers(1);
    glEnable(GL_TEXTURE_2D);
    gl98_dos_panel(layer->logical_rect);
    draw_foreground(frame,scratch,layer->logical_rect);
    *triangles=used/3;
    int result=fresh ? 2 : 1;
    fresh=0;
    return result;
}
