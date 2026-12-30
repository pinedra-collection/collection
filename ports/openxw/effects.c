#include "effects.h"
#include "gl98.h"
#include "xw/flight/object/anim.h"
#include "xw/flight/object/object.h"
#include "xw/render/std3d.h"
#include "xw_runtime/snapshot/render_capture.h"
#include "xw_runtime/runtime/flight_types.h"
#include "xw/assets/model_mesh.h"
#include "xw_remaster/render_math.h"
#include "star_batch.h"
#include "laser_batch.h"
#include "xw/flight/object/create.h"
#include "xw/flight/object/laser.h"
#include "xw/flight/xw.h"
#include "xw/render/renderer.h"
#include <math.h>
#include <string.h>
#include <stdlib.h>
#ifdef XW_CAPTURE
#include <stdio.h>
unsigned fx_lasers_drawn;
#endif

unsigned fx_mask;
int fx_enabled(int effect) { return gl98_modern && (fx_mask & (1u<<effect)); }

// A single alternating 2x2 square is also a diagonal stroke in the VGA
// fonts. Require shading to repeat across four columns and three rows.
// Read the unmodified rows so overlapping blocks keep the same brightness.
void fx_smooth(uint32_t *p,int w,int h)
{
    uint32_t row[3][640];
    if(w>640 || w<4 || h<3) return;
    memcpy(row[0],p,w*4);
    memcpy(row[1],p+w,w*4);
    for(int y=2;y<h;y++) {
        const uint32_t *a=row[(y-2)%3], *b=row[(y-1)%3];
        uint32_t *c=row[y%3];
        memcpy(c,p+y*w,w*4);
        for(int x=3;x<w;x++) {
            uint32_t u=a[x-1],v=a[x];
            if(u==v || u!=a[x-3] || v!=a[x-2] || ((u&v)>>24)!=255) continue;
            if(b[x]!=u || b[x-1]!=v || b[x-2]!=u || b[x-3]!=v ||
               c[x]!=v || c[x-1]!=u || c[x-2]!=v || c[x-3]!=u) continue;
            if(abs((int)(u&255)-(int)(v&255))>70 ||
               abs((int)((u>>8)&255)-(int)((v>>8)&255))>70 ||
               abs((int)((u>>16)&255)-(int)((v>>16)&255))>70) continue;
            uint32_t mid=(u&v)+(((u^v)&0xfefefefeu)>>1);
            for(int j=0;j<3;j++) {
                uint32_t *q=p+(y-j)*w+x;
                q[0]=q[-1]=q[-2]=q[-3]=mid;
            }
        }
    }
}

typedef struct { float x,y,z; } V;
static V sub(V a,V b) { return (V){a.x-b.x,a.y-b.y,a.z-b.z}; }
static V mul(V a,float k) { return (V){k*a.x,k*a.y,k*a.z}; }
static float dot(V a,V b) { return a.x*b.x+a.y*b.y+a.z*b.z; }
static V unit(V v) { return mul(v,1.f/sqrtf(fmaxf(dot(v,v),1.e-12f))); }
static V rotate(const float *m,V p)
{
    return (V){dot((V){m[0],m[1],m[2]},p),dot((V){m[3],m[4],m[5]},p),dot((V){m[6],m[7],m[8]},p)};
}
static uint8_t byte(float v) { return (uint8_t)fminf(255,fmaxf(0,v)); }

typedef struct { V pos, color; float inv_range2; } Light;
typedef struct { float xyzw[4]; uint8_t color[4]; } Pixel;
enum { LIGHTS=16, ENGINES=128, SEGMENTS=32, RINGS=7 };
static Light lights[LIGHTS];
static unsigned nlights;
static V sun;
static int valid,hyper,dos_view;
static float cx,cy,fx,fy,phase;
static StarHalos dos_halos;
static Pixel engines[ENGINES*24];
static unsigned ne;
static BoltBatch shots;
static float camera_rows[9];

// Called only for visible projectile models. Keep missiles, other objects
// and software rendering on the original engine paths.
static int laser(unsigned index,int dos)
{
    if(!fx_enabled(FX_LASERS) || !valid || dos!=dos_view || (!dos && !g_useHardware3D)) return 0;
    const ObjectRecord *o=&g_objectTable[index];
    int type=XwFlightTypes_ProjectileIndex(o->objectType);
    if(type<0 || type>=6) return 0;
    V axis=rotate(camera_rows,(V){o->cachedForwardX,o->cachedForwardY,o->cachedForwardZ});
    return bolt_add(&shots,type/2,g_projectileLaunchOffsetByType[type],
                    g_objectViewX,g_objectViewY,g_objectViewZ,axis.x,axis.y,axis.z,
                    cx,cy,fx,dos ? fy : fx,gl98_height,dos,g_std3DZCmpMask==STD3D_ZCMP_LESS);
}

void __real_RenderScene_DrawRollAlignedObjectModel(uint16_t);
void __wrap_RenderScene_DrawRollAlignedObjectModel(uint16_t index)
{
    if(!laser(index,0)) __real_RenderScene_DrawRollAlignedObjectModel(index);
}

void __real_Dos94_DRAW_drawlaser(uint16_t);
void __wrap_Dos94_DRAW_drawlaser(uint16_t index)
{
    if(!laser(index,1)) __real_Dos94_DRAW_drawlaser(index);
}

void fx_draw_lasers(int dos)
{
    if(!shots.count || dos_view!=dos || !fx_enabled(FX_LASERS)) return;
#ifdef XW_CAPTURE
    fx_lasers_drawn+=shots.count;
    const BoltVertex *v=shots.vertices;
    fprintf(stderr,"FX lasers %u tail %.1f %.1f head %.1f %.1f\n",
            shots.count,v[0].x,v[0].y,v[2].x,v[2].y);
#endif
    bolt_draw(&shots,dos || g_std3DZCmpMask==STD3D_ZCMP_LESS);
    // DOS can present a cached scene again before the next simulation tick.
    if(!dos) shots.count=0;
}

void fx_shutdown(void) { bolt_shutdown(&shots); }
static const float circle[8][2]={{1,0},{.7071f,.7071f},{0,1},{-.7071f,.7071f},
    {-1,0},{-.7071f,-.7071f},{0,-1},{.7071f,-.7071f}};

static void halo(Pixel *dst,int n,float x,float y,float z,float r,V color)
{
    Pixel centre={{x,y,z,1},{byte(color.x),byte(color.y),byte(color.z),255}};
    for(int i=0;i<n;i++) {
        *dst++=centre;
        for(int j=0;j<2;j++) {
            const float *d=circle[((i+j)*8/n)&7];
            *dst++=(Pixel){{x+r*d[0],y+r*d[1],z,1},{0,0,0,255}};
        }
    }
}
void fx_star(float x,float y,unsigned brightness)
{
    // DOS uses palette cycling and supplies its own visible subset.
    if(fx_enabled(FX_STARS)) star_halo(&dos_halos,x,y,brightness);
}

// DOS engines use three palette-cycled materials. A visible exhaust face
// supplies the actual centre, scale and depth even on an articulated wing.
void fx_exhaust(float x,float y,float z,float radius,int material)
{
    if(!fx_enabled(FX_EXHAUST) || ne>=ENGINES || material<244 || material>246) return;
    const V colors[]={{52,210,82},{255,86,54},{80,165,255}};
    halo(engines+ne++*24,8,x,y,z-.0001f,fminf(45,fmaxf(3,radius)),colors[material-244]);
}

// The DX5 mesh stream omits emissive sockets. Approximate nozzle locations
// in the model's side/aft/up frame using fractions of its loaded extent.
static void drive(const XwRenderSnapshot *s,const XwSnapObject *o,V pos)
{
    if(o->craft_index>=s->craft_count || o->type>=MODEL_TYPE_RECORD_COUNT || pos.z<=0 ||
       (!s->camera.external && XwRenderMath_SameObject(o->id,s->camera.focus))) return;
    const XwSnapCraft *craft=s->crafts+o->craft_index;
    if(!craft->engine_count || craft->engine_count>4) return;
    float size=g_modelTypeTable[o->type].maxBoundsExtent;
    if(size<1 || fx*size<pos.z*6) return;
    float pose[16];
    XwRenderMath_ObjectMatrix(o,s->flight_version,s->camera.world_pos,pose);
    V axes[3];
    for(int i=0;i<3;i++)
        axes[i]=unit(rotate(s->camera.rows,(V){pose[i],pose[4+i],pose[8+i]}));
    float facing=-dot(axes[1],unit(pos));
    if(facing<=.12f) return;
    int xwing=o->type==XW_OBJ_X_WING;
    int tie=o->type>=XW_OBJ_TIE_FIGHTER && o->type<=XW_OBJ_TIE_ADVANCED;
    int paired=o->type==XW_OBJ_Y_WING || o->type==XW_OBJ_A_WING;
    V color=tie ? (V){56,207,110} : (V){240,88,58};
    unsigned count=xwing?4:paired?2:1;
    for(unsigned i=0;i<count && ne<ENGINES;i++) {
        float power=craft->engine_output_q16[i%craft->engine_count]/65535.f;
        if(power<=0) continue;
        float offset=xwing?.098f:paired?.19f:0;
        float height=xwing?.067f:0;
        V tail=sub(pos,mul(axes[1],-size*(xwing?.334f:tie?.27f:.49f)));
        tail=sub(tail,mul(axes[0],(i&1?offset:-offset)*size));
        tail=sub(tail,mul(axes[2],(i&2?height:-height)*size));
        if(tail.z<=1) continue;
        float x=cx+fx*tail.x/tail.z,y=cy+fy*tail.y/tail.z;
        float radius=fminf(43,fx*size*(xwing?.069f:.12f)/tail.z);
        if(radius<1 || x<-radius || y<-radius || x>gl98_width+radius || y>gl98_height+radius) continue;
        float depth=1/(1+tail.z/2048);
        if(g_std3DZCmpMask==STD3D_ZCMP_LESS) depth=1-depth;
        halo(engines+ne++*24,8,x,y,depth,radius,mul(color,facing*power));
    }
}

static void add_light(const XwSnapObject *o,V pos)
{
    V color;
    float range=2400;
    if(o->genus==XW_GENUS_EXPLOSION_EFFECT) {
        color=(V){185,93,35};
        range=9600;
    } else if(o->genus==XW_GENUS_PLAYER_PROJECTILE || o->genus==XW_GENUS_OTHER_PROJECTILE) {
        switch(XwFlightTypes_CanonicalType(o->type)) {
        case XW_OBJ_LASER_143: case XW_OBJ_LASER_144: color=(V){155,32,14}; break;
        case XW_OBJ_LASER_145: case XW_OBJ_LASER_146: color=(V){18,148,42}; break;
        case XW_OBJ_ION_147: case XW_OBJ_ION_148: color=(V){40,72,168}; break;
        case XW_OBJ_WARHEAD_149: color=(V){106,60,203}; break;
        case XW_OBJ_TRACKED_WARHEAD: color=(V){180,88,36}; break;
        default: return;
        }
    } else return;
    if(pos.z < -range) return;
    unsigned slot=nlights;
    if(slot==LIGHTS) {
        float far=pos.z;
        for(unsigned i=0;i<nlights;i++) if(lights[i].pos.z>far) {
            far=lights[i].pos.z;
            slot=i;
        }
        if(slot==LIGHTS) return;
    } else ++nlights;
    lights[slot]=(Light){pos,color,1/(range*range)};
}

// Both engines capture the world before submitting geometry. Copy only
// numbers needed by this view, never retain a borrowed snapshot.
void __real_XwRenderCapture_CaptureWorld(void);
void __wrap_XwRenderCapture_CaptureWorld(void)
{
    __real_XwRenderCapture_CaptureWorld();
    shots.count=dos_halos.count=ne=nlights=valid=hyper=0;
    if(!gl98_modern || !(fx_mask & ~((1u<<FX_SMOOTH)|(1u<<FX_STARS)))) return;
    const XwRenderSnapshot *s=XwRenderCapture_Pending();
    if(!s || !s->camera.focal_x || !s->camera.screen_width || !s->camera.screen_height) return;
    const XwSnapCamera *cam=&s->camera;
    if(fx_enabled(FX_LASERS)) memcpy(camera_rows,cam->rows,sizeof camera_rows);
    float sx=(float)gl98_width/cam->screen_width,sy=(float)gl98_height/cam->screen_height;
    cx=(cam->viewport.x+cam->center_x)*sx;
    cy=(cam->viewport.y+cam->center_y+cam->projection_offset_y)*sy;
    fx=cam->focal_x*sx;
    fy=cam->focal_x*sy*(cam->aspect_y_q16?cam->aspect_y_q16/65536.f:1.f);
    const int32_t *d=s->appearance.direction_q15;
    sun=unit(rotate(cam->rows,(V){d[0],d[1],d[2]}));
    valid=1;
    dos_view=s->flight_version!=98;
    unsigned h=s->hyperspace.phase;
    hyper=h==ANIM_HYPERSPACE_DEPART || h==ANIM_HYPERSPACE_EXTERNAL || h==ANIM_HYPERSPACE_RETURN;
    phase=s->hyperspace.elapsed_ticks*.017f;
#ifdef XW_CAPTURE
    // Exercise the tunnel without jumping out of the training mission.
    if(getenv("XW_TEST_TUNNEL")) {
        hyper=1;
        phase=s->simulation_ticks*.017f;
    }
#endif
    int lighting=fx_enabled(FX_LIGHTS), exhaust=!dos_view && fx_enabled(FX_EXHAUST);
    unsigned count=(lighting || exhaust) ? s->object_count : 0;
    for(unsigned i=0;i<count;i++) {
        const XwSnapObject *o=s->objects+i;
        if(o->slot_class==XW_SNAP_SLOT_MISSION) continue;
        float delta[3];
        XwRenderMath_Local(cam->world_pos,o->world_pos,delta);
        V pos=rotate(cam->rows,(V){delta[0],delta[1],delta[2]});
        if(lighting) add_light(o,pos);
        if(exhaust) drive(s,o,pos);
    }
#ifdef XW_CAPTURE
    fprintf(stderr,"FX view %u mask %u lights %u engines %u phase %u sun %.2f %.2f %.2f focal %.2f %.2f\n",
            s->flight_version,fx_mask,nlights,ne,h,sun.x,sun.y,sun.z,fx,fy);
#endif
}

// Inverse of the two projection paths. DOS stores z/(z+32768), while
// Direct3D's reciprocal W is focal length in source pixels divided by Z.
static V unproject(const float *v,int dos)
{
    float z=dos ? 32768*v[2]/fmaxf(.000001f,1-v[2]) : fx/(gl98_scale*fmaxf(v[3],.000001f));
    return (V){(v[0]-cx)*z/fx,(v[1]-cy)*z/fy,z};
}
void fx_shade(float const *a,float const *b,float const *c,uint8_t *ca,uint8_t *cb,uint8_t *cc,int dos)
{
    if(!valid || dos_view!=dos || (!nlights && !fx_enabled(FX_SPECULAR))) return;
    V p[]={unproject(a,dos),unproject(b,dos),unproject(c,dos)};
    V u=sub(p[1],p[0]),v=sub(p[2],p[0]);
    V normal=unit((V){u.y*v.z-u.z*v.y,u.z*v.x-u.x*v.z,u.x*v.y-u.y*v.x});
    if(dot(normal,p[0])>0) normal=mul(normal,-1);
    uint8_t *colors[]={ca,cb,cc};
    for(int i=0;i<3;i++) {
        V light={0};
        if(fx_enabled(FX_SPECULAR)) {
            V halfway=unit(sub(sun,unit(p[i])));
            float f=fmaxf(0,dot(normal,halfway));
            f*=f; f*=f; f*=f;
            light=mul((V){64,70,78},f);
        }
        for(unsigned j=0;j<nlights;j++) {
            V delta=sub(lights[j].pos,p[i]);
            float falloff=1-dot(delta,delta)*lights[j].inv_range2;
            if(falloff<=0) continue;
            float facing=fmaxf(0,dot(normal,unit(delta)));
            light=sub(light,mul(lights[j].color,-falloff*falloff*(.22f+.78f*facing)));
        }
        uint8_t *rgb=colors[i];
        rgb[0]=byte(rgb[0]+light.x);
        rgb[1]=byte(rgb[1]+light.y);
        rgb[2]=byte(rgb[2]+light.z);
    }
}

static void draw(const Pixel *p,unsigned count,int depth)
{
    if(!count) return;
    if(depth) {
        glEnable(GL_DEPTH_TEST);
        glDepthFunc(depth==2 ? GL_GEQUAL : GL_LEQUAL);
    } else glDisable(GL_DEPTH_TEST);
    glDepthMask(GL_FALSE);
    glDisable(GL_ALPHA_TEST);
    glDisable(GL_TEXTURE_2D);
    glEnable(GL_BLEND);
    glBlendFunc(GL_ONE,GL_ONE);
    glDisableClientState(GL_TEXTURE_COORD_ARRAY);
    glEnableClientState(GL_VERTEX_ARRAY);
    glEnableClientState(GL_COLOR_ARRAY);
    glVertexPointer(4,GL_FLOAT,sizeof *p,p->xyzw);
    glColorPointer(4,GL_UNSIGNED_BYTE,sizeof *p,p->color);
    glDrawArrays(GL_TRIANGLES,0,count);
    glDisable(GL_BLEND);
    glEnable(GL_TEXTURE_2D);
}

static void tunnel(void)
{
    // A small polar mesh with a travelling brightness wave. The game clock
    // freezes the tunnel on pause and keeps playback independent of FPS.
    Pixel ring[RINGS][SEGMENTS], strip[SEGMENTS*6];
    for(int r=0;r<RINGS;r++) {
        float t=r/(RINGS-1.f);
        float radius=gl98_height*1.25f*t*t;
        for(int i=0;i<SEGMENTS;i++) {
            float a=i*6.2831853f/SEGMENTS;
            float b=t*(.55f+.21f*sinf(9*a+phase-7*t)+.18f*cosf(5*a+12*t-phase*2));
            a+=t*.5f+phase*.14f;
            ring[r][i]=(Pixel){{cx+radius*cosf(a),cy+radius*sinf(a),0,1},
                {byte(33*b),byte(105*b),byte(245*b),255}};
        }
    }
    for(int r=1;r<RINGS;r++) {
        for(int i=0;i<SEGMENTS;i++) {
            int j=(i+1)%SEGMENTS;
            Pixel *p=strip+i*6;
            p[0]=p[3]=ring[r-1][i]; p[1]=ring[r][i];
            p[2]=p[4]=ring[r][j]; p[5]=ring[r-1][j];
        }
        draw(strip,SEGMENTS*6,0);
    }
}

void fx_sky(void)
{
    if(!gl98_modern) return;
    if(hyper && fx_enabled(FX_HYPER)) {
        tunnel();
        if(!dos_view) hyper=0;
    }
#ifdef XW_CAPTURE
    if(dos_halos.count && fx_enabled(FX_STARS)) fprintf(stderr,"FX stars %u\n",dos_halos.count);
#endif
    if(fx_enabled(FX_STARS)) star_halos_draw(&dos_halos);
    dos_halos.count=0;
}

void fx_draw_glows(int dos)
{
#ifdef XW_CAPTURE
    if(fx_enabled(FX_EXHAUST) && ne) fprintf(stderr,"FX exhaust %u\n",ne);
#endif
    if(!fx_enabled(FX_EXHAUST) || !ne || dos_view!=dos) return;
    draw(engines,ne*24,dos || g_std3DZCmpMask==STD3D_ZCMP_LESS ? 1:2);
    if(!dos) ne=0;
}
