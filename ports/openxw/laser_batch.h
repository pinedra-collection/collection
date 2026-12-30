#pragma once
// Shared Modern laser renderer. The original game selects visible shots
// and supplies the head and forward vector in camera coordinates.
#include <pinedra_gl.h>
#include <math.h>
#include <stdint.h>

enum { BOLT_RED, BOLT_GREEN, BOLT_ION, BOLT_LIMIT=128 };
typedef struct { float x,y,z,w,u,v; uint8_t rgba[4]; } BoltVertex;
typedef struct {
    GLuint texture;
    unsigned count;
    BoltVertex vertices[BOLT_LIMIT*4];
    uint16_t indices[BOLT_LIMIT*6];
} BoltBatch;

static inline float bolt_clamp(float x) { return fminf(1.f,fmaxf(0.f,x)); }

// Three streaks in a power-of-two atlas. Keep a transparent guard between
// colors. The shoulder narrows and fades toward the muzzle.
static inline void bolt_texture(BoltBatch *batch)
{
    static const uint8_t colors[][3]={{255,26,38},{30,255,68},{50,135,255}};
    uint8_t texels[128][64][4]={0};
    for(int k=0;k<3;k++) for(int y=1;y<31;y++) for(int x=1;x<63;x++) {
        float u=(x+.5f)/64, v=(y-15.5f)/16;
        float cap=fmaxf(0,(u-.76f)/.22f), side=v/(.43f+.57f*u);
        float d=sqrtf(cap*cap+side*side);
        float core=bolt_clamp((.45f-d)*8)*bolt_clamp((u-.04f)*4);
        uint8_t *p=texels[32*k+y][x];
        for(int i=0;i<3;i++) p[i]=colors[k][i]+(255-colors[k][i])*core;
        p[3]=255*bolt_clamp((.97f-d)*2.4f)*bolt_clamp((u-.01f)*4);
    }
    glGenTextures(1,&batch->texture);
    glBindTexture(GL_TEXTURE_2D,batch->texture);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,GL_CLAMP_TO_EDGE);
    glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA,64,128,0,GL_RGBA,GL_UNSIGNED_BYTE,texels);
}

// Return zero to retain the native model. Clip in eye space before dividing
// by Z, including shots passing the camera and those aimed straight at it.
static inline int bolt_add(BoltBatch *batch,unsigned hue,float length,
                           float x,float y,float z,float ax,float ay,float az,
                           float cx,float cy,float fx,float fy,int height,int dos,int less)
{
    if(hue>BOLT_ION || batch->count>=BOLT_LIMIT || !(length>0 && fx>0 && fy>0)) return 0;
    float norm=ax*ax+ay*ay+az*az;
    if(!(norm>0)) return 0;
    float k=length/sqrtf(norm);
    float px[]={x-ax*k,x}, py[]={y-ay*k,y}, pz[]={z-az*k,z};
    if(pz[0]<1 && pz[1]<1) return 1;
    // Clip against a guard band around the view so near shots never
    // submit out-of-range screen coordinates to the fixed-point rasterizer.
    for(int plane=0;plane<5;plane++) {
        float d[2];
        for(int j=0;j<2;j++) {
            float u=cx*pz[j]+fx*px[j], v=cy*pz[j]+fy*py[j];
            float margin=height*.06f*pz[j];
            d[j]=plane==0 ? pz[j]-1 : plane==1 ? u+margin :
                 plane==2 ? height*(4.f/3)*pz[j]-u+margin :
                 plane==3 ? v+margin : height*pz[j]-v+margin;
        }
        if(d[0]<0 && d[1]<0) return 1;
        if(d[0]<0 || d[1]<0) {
            int a=d[0]<0 ? 0:1, b=1-a;
            float t=d[a]/(d[a]-d[b]);
            px[a]+=t*(px[b]-px[a]); py[a]+=t*(py[b]-py[a]); pz[a]+=t*(pz[b]-pz[a]);
        }
    }
    float radius=length*.023f*fx;
    float opacity=bolt_clamp((radius/fminf(pz[0],pz[1])-.1f)*2.5f);
    if(opacity<=0) return 1;
    for(int j=0;j<2;j++) {
        px[j]=cx+fx*px[j]/pz[j];
        py[j]=cy+fy*py[j]/pz[j];
    }
    float dx=px[1]-px[0],dy=py[1]-py[0],size=sqrtf(dx*dx+dy*dy);
    float u=size>.001f ? dx/size : 1, v=size>.001f ? dy/size : 0;
    unsigned base=batch->count*4;
    for(int j=0;j<2;j++) {
        float r=fminf(height*.018f,fmaxf(1.85f,radius/pz[j]));
        float depth=dos ? pz[j]/(pz[j]+32768.f) : 2048.f/(pz[j]+2048.f);
        if(!dos && less) depth=1-depth;
        float end=j ? r : -r;
        for(int h=0;h<2;h++) {
            float side=h ? r:-r;
            batch->vertices[base+2*j+h]=(BoltVertex){
                px[j]+u*end-v*side,py[j]+v*end+u*side,depth,1,j,(hue+h)*.25f,
                {255,255,255,(uint8_t)(opacity*255)}};
        }
    }
    static const uint8_t corners[]={0,2,1,1,2,3};
    for(int j=0;j<6;j++) batch->indices[batch->count*6+j]=base+corners[j];
    batch->count++;
    return 1;
}

static inline void bolt_draw(BoltBatch *batch,int less)
{
    if(!batch->count) return;
    glEnable(GL_TEXTURE_2D);
    if(!batch->texture) bolt_texture(batch);
    else glBindTexture(GL_TEXTURE_2D,batch->texture);
    glEnable(GL_DEPTH_TEST);
    glDepthFunc(less ? GL_LEQUAL : GL_GEQUAL);
    glDepthMask(GL_FALSE);
    glDisable(GL_ALPHA_TEST);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA);
    glTexEnvi(GL_TEXTURE_ENV,GL_TEXTURE_ENV_MODE,GL_MODULATE);
    glEnableClientState(GL_VERTEX_ARRAY);
    glEnableClientState(GL_TEXTURE_COORD_ARRAY);
    glEnableClientState(GL_COLOR_ARRAY);
    const BoltVertex *p=batch->vertices;
    glVertexPointer(4,GL_FLOAT,sizeof *p,&p->x);
    glTexCoordPointer(2,GL_FLOAT,sizeof *p,&p->u);
    glColorPointer(4,GL_UNSIGNED_BYTE,sizeof *p,p->rgba);
    glDrawElements(GL_TRIANGLES,6*batch->count,GL_UNSIGNED_SHORT,batch->indices);
    glTexEnvi(GL_TEXTURE_ENV,GL_TEXTURE_ENV_MODE,GL_REPLACE);
    glDisable(GL_BLEND);
}

static inline void bolt_shutdown(BoltBatch *batch)
{
    if(batch->texture) glDeleteTextures(1,&batch->texture);
    batch->texture=batch->count=0;
}
