#include "rs3d_decls.h"
#include "pinedra_gl.h"
#include "video.h"

enum { ParticleSize = 16, ParticleMask = ParticleSize - 1 };
static const float alpha_cutoff = .05f;

typedef struct {
    ushort w,h,format;
    GLuint texture;
    int filter;
    uchar alpha[ParticleSize * ParticleSize];
} Surface;

static Surface surfaces[4096];
static int next_tex, bound, filter, next_level;
void scene_textures(void) { next_level=1; }
static float focal_pixels;
static float fog_start, fog_end, fog_color[4];
extern float video_options(int *filter);

void init_draw(void)
{
    static hal_vec3 points[25];
    static hal_color colors[25];
    static float heights[25];

    hal_hm_points=points;
    hal_hm_colors=colors;
    hal_hm_heights=heights;
}

ushort hal_d3d_CreateTexture(ushort id, hal_tex_info *tex, hal_rgb *pal, ushort w, ushort h, ushort format, uchar mips, uchar shift, hal_rgba *key, char *name)
{
    if (id == 0xffff)
        id = ++next_tex;

    if (id >= 4096 || w>1024 || h>1024)
        exit(9);

    Surface *s=surfaces+id;
    const int update=s->texture && s->w==w && s->h==h;
    s->w=w;
    s->h=h;
    s->format=format;
    if (!tex || !tex->data[0] || !w || !h)
        return id;

    uchar *src=tex->data[0];
    const int type=format&15;
    const int alpha=(format&0x8000)!=0;
    static hal_rgba pixels[1024*1024];

    for (int i=0;i<w*h;i++) {
        hal_rgba c={255,255,255,255};
        if (type<2 && pal) {
            int index=type ? src[i] : (src[i/2]>>((i&1)?0:4))&15;
            if (alpha)
                c=((hal_rgba*)pal)[index];
            else
                memcpy(&c,pal+index,3);
        } else if (type==2) {
            ushort v=((ushort*)src)[i];
            c.r=(v>>7)&248;
            c.g=(v>>2)&248;
            c.b=(v<<3)&248;
            if (alpha && !(v&32768))
                c.a=0;
        } else if (type==3) {
            memcpy(&c,src+(3+alpha)*i,3+alpha);
        } else if (type==4 || type==5) {
            int value;
            if (type==4) {
                value=alpha ? src[i]>>4 : (src[i/2]>>((i&1)?0:4))&15;
                value*=17;
                if (alpha)
                    c.a=(src[i]&15)*17;
            } else {
                value=src[i*(1+alpha)];
                if (alpha)
                    c.a=src[2*i+1];
            }
            if (format&0x2000)
                c.a=value;
            else
                c.r=c.g=c.b=value;
        }

        if ((format&0x4000) && key && c.r==key->r && c.g==key->g && c.b==key->b)
            c.a=0;
        pixels[i]=c;
    }

    if (w == ParticleSize && h == ParticleSize) {
        for (int i = 0; i < ParticleSize * ParticleSize; ++i)
            s->alpha[i] = pixels[i].a;
    }

    if (!s->texture) {
        glGenTextures(1,&s->texture);
        s->filter=-1;
    }

    glBindTexture(GL_TEXTURE_2D,s->texture);
    bound=-1;
    if (update) {
        glTexSubImage2D(GL_TEXTURE_2D,0,0,0,w,h,GL_RGBA,GL_UNSIGNED_BYTE,pixels);
    } else {
        glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA,w,h,0,GL_RGBA,GL_UNSIGNED_BYTE,pixels);
        if (!next_level || (name && name[0]=='s' && name[1]=='k' && name[2]=='y')) {
            glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,GL_CLAMP_TO_EDGE);
            glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,GL_CLAMP_TO_EDGE);
        }
        glGenerateMipmap(GL_TEXTURE_2D);
    }
    return id;
}

void hal_d3d_DeleteTexture(ushort id)
{
    if (id < 4096 && surfaces[id].texture) {
        glDeleteTextures(1,&surfaces[id].texture);
        surfaces[id].texture=0;
        bound=-1;
    }
}

void hal_d3d_GetTextureSize(ushort id, ushort *w, ushort *h)
{
    *w=surfaces[id].w;
    *h=surfaces[id].h;
}
bool hal_d3d_IsTextureFormat(ushort id, ushort fmt) { return surfaces[id].format==fmt; }

static int texture(int mat)
{
    if ((unsigned)mat>=2048 || !(hal_materials[mat].flags&1))
        return 0;
    ushort id=hal_materials[mat].tex_id;
    return id<4096 && surfaces[id].texture ? id : 0;
}

static void bind(int id)
{
    if (bound==id)
        return;

    bound=id;
    if (!id) {
        glDisable(GL_TEXTURE_2D);
        return;
    }
    Surface *s=surfaces+id;
    glEnable(GL_TEXTURE_2D);
    glBindTexture(GL_TEXTURE_2D,s->texture);
    if (s->filter!=filter) {
        static const int modes[]={GL_LINEAR,GL_LINEAR_MIPMAP_NEAREST,GL_LINEAR_MIPMAP_LINEAR,GL_NEAREST};
        glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,modes[filter]);
        glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,filter==3 ? GL_NEAREST : GL_LINEAR);
        s->filter=filter;
    }
}

typedef struct {
    hal_vec3 point;
    hal_rgba color;
    float u,v;
} DrawVertex;

enum { PatchLimit=128, VertexLimit=PatchLimit*25, TextureCount=4096 };
static DrawVertex vertices[VertexLimit];
static ushort elements[PatchLimit*96];

static void terrain_batch(int id,int count)
{
    bind(id);
    glDrawElements(GL_TRIANGLES,count,GL_UNSIGNED_SHORT,elements);
}

static void distant_patch(const hal_hmtile *t, int base, ushort *idx)
{
    const int stride = 4 >> t->color_shift;
    const float x = t->x / 256.f;
    const float y = t->y / 256.f;
    const float z = t->z / 256.f;
    const float step = t->step / 64.f;

    for (int i = 0; i < 4; ++i) {
        const int col = i & 1;
        const int row = i >> 1;
        const float h = t->heights[row * 20 + col * 4] / 16.f;
        const hal_rgba c = t->colors[(row * (stride + 1) + col) * stride];
        vertices[base + i] = (DrawVertex){{x + col * step, y + h, z + row * step},
                                          {c.r,c.g,c.b,255}, col, 1 - row};
    }

    idx[0] = base;
    idx[1] = base + 2;
    idx[2] = base + 1;
    idx[3] = base + 1;
    idx[4] = base + 2;
    idx[5] = base + 3;
}

static void terrain(hal_hmtile *head)
{
    profile_stage(Terrain);

    // Reorder only depth-tested opaque terrain. Keep both of the game's LOD passes separate.
    static hal_hmtile *patches[8192];
    static ushort next[8192],first[TextureCount],ids[TextureCount];

    // The scissor lets Pinedra reject off-screen indexed triangles before packing vertices.
    glScissor(0, 0, mister_width, mister_height);
    glEnable(GL_SCISSOR_TEST);

    // The terrain grid winds clockwise when viewed from above.
    glFrontFace(GL_CW);
    glEnable(GL_CULL_FACE);

    glDisable(GL_BLEND);
    glDisable(GL_ALPHA_TEST);
    while (head) {
        int groups=0;
        for (int i=1;head && i<8192;i++,head=head->next) {
            int id=texture(head->mat_id);
            if (!first[id])
                ids[groups++]=id;

            patches[i]=head;
            next[i]=first[id];
            first[id]=i;
        }

        for (int g=0;g<groups;g++) {
            int id=ids[g];
            int points=0,indices=0;
            for (int j=first[id];j;j=next[j]) {
                hal_hmtile *t=patches[j];
                if (t->size>5 || t->lods[0]>2 || t->size <= (1 << t->lods[0]))
                    continue;

                if (points+25>VertexLimit || indices+96>PatchLimit*96) {
                    terrain_batch(id,indices);
                    points=indices=0;
                }

                // The coarsest grid has four corners and no intermediate points to blend.
                if (t->size == 5 && t->lods[0] == 2 && t->color_shift <= 2) {
                    distant_patch(t, points, elements + indices);
                    points += 4;
                    indices += 6;
                    continue;
                }

                float fracs[5];
                for (int i=0;i<5;i++)
                    fracs[i]=t->blends[i]/65536.f;

                hal_hm_BuildGrid(t->heights,t->colors,t->lods,fracs,t->color_shift,t->size);
                hal_hm_BuildPoints(t->step,t->x/256.f,t->y/256.f,t->z/256.f);
                const int d=hal_hm_dim;
                const float scale=1.f/(d-1);

                for (int row=0;row<d;row++) {
                    for (int col=0;col<d;col++) {
                        const int i=row*d+col;
                        const hal_color c=hal_hm_colors[i];
                        vertices[points]=(DrawVertex){hal_hm_points[i],{c.r,c.g,c.b,255},col*scale,1-row*scale};

                        if (row+1<d && col+1<d) {
                            elements[indices++]=points;
                            elements[indices++]=points+d;
                            elements[indices++]=points+1;
                            elements[indices++]=points+1;
                            elements[indices++]=points+d;
                            elements[indices++]=points+d+1;
                        }
                        points++;
                    }
                }
            }

            if (indices)
                terrain_batch(id,indices);
            first[id]=0;
        }
    }

    glDisable(GL_CULL_FACE);
    glFrontFace(GL_CCW);
    glDisable(GL_SCISSOR_TEST);
    glEnable(GL_ALPHA_TEST);
    glEnable(GL_BLEND);
    profile_stage(Geometry);
}

static void faces(hal_mesh *m)
{
    int primitive = 0;
    int count = 0;

    for (hal_prim_group *g = m->list.face; g; g = g->next) {
        uint *f = g->faces;

        for (uint i = 0; i < g->face_num; i++, f += (f[1] >> 24) & 63) {
            const uint flags = f[0], mode = f[1];

            if (flags & 256)
                continue;

            const ushort *vi = (ushort *)(f + ((mode >> 18) & 63));
            const short *uv = (short *)(f + (mode & 63));
            const hal_rgba *colors = (hal_rgba *)(f + ((mode >> 12) & 63));
            const int n = (flags & 8) ? 4 : 3;
            const int id = (flags & 4) ? texture(f[2] >> 16) : 0;

            if (primitive != n || bound != id || count + n > VertexLimit) {
                if (count)
                    glDrawArrays(primitive == 4 ? GL_QUADS : GL_TRIANGLES, 0, count);

                bind(id);
                primitive = n;
                count = 0;
            }

            for (int k = 0; k < n; k++) {
                DrawVertex *out = &vertices[count++];
                hal_rgba c = {255,255,255,255};

                if ((mode >> 12) & 63)
                    c = colors[flags & 16 ? k : 0];

                if (!(flags & 2))
                    c.a = 255;

                out->color = c;
                out->u = id ? uv[k * 2] / 4096.f : 0;
                out->v = id ? uv[k * 2 + 1] / 4096.f : 0;

                if (m->format & 1) {
                    out->point = ((const hal_vec3 *)m->vertices)[vi[k]];
                } else {
                    const short *v = (short *)m->vertices + 4 * vi[k];
                    out->point = (hal_vec3){v[0] / 256.f, v[1] / 256.f, v[2] / 256.f};
                }
            }
        }
    }

    if (count)
        glDrawArrays(primitive == 4 ? GL_QUADS : GL_TRIANGLES, 0, count);
}

static void rect(float x,float y,float z,float w,float h)
{
    glBegin(GL_QUADS);
    glTexCoord2f(0,0);
    glVertex3f(x,y,z);
    glTexCoord2f(1,0);
    glVertex3f(x+w,y,z);
    glTexCoord2f(1,1);
    glVertex3f(x+w,y+h,z);
    glTexCoord2f(0,1);
    glVertex3f(x,y+h,z);
    glEnd();
}

static int screen_limit(float v, int limit)
{
    return v < 0 ? 0 : v > limit ? limit : (int)v;
}

static bool clip_particle(const Surface *tex, const sfx_sprite *s, const hal_vec3 *v)
{
    if (tex->w != ParticleSize || tex->h != ParticleSize)
        return false;

    const float scale = focal_pixels / v->z;
    const float dx = scale * s->width / ParticleSize;
    const float dy = scale * s->height / ParticleSize;

    // At this magnification the sprite samples level zero exclusively.
    if (!(dx >= 16 && dy >= 16))
        return false;

    const int threshold = (int)(alpha_cutoff * 255) * 255;
    const float left = v->x - s->width * .5f;
    const float top = v->y - s->height * .5f;
    const float x0 = mister_width * .5f + left * scale;
    const float y0 = mister_height * .5f + top * scale;
    int y1 = 0, y2 = 0;
    int x1 = mister_width, x2 = 0;

    glEnable(GL_SCISSOR_TEST);

    // Include the wrapped edge texels and a guard for bilinear sampling and coordinate rounding.
    for (int row = -1; row <= ParticleSize; ++row) {
        const int lo = screen_limit(y0 + (row - .55f) * dy - 2, mister_height);
        const int hi = screen_limit(y0 + (row + 1.55f) * dy + 3, mister_height);

        if (hi <= lo)
            continue;

        if (lo > y2 && x2 > x1) {
            glScissor(x1, mister_height - y2, x2 - x1, y2 - y1);
            rect(left, top, v->z, s->width, s->height);
            x1 = mister_width;
            x2 = 0;
        }

        for (int col = -1; col <= ParticleSize; ++col) {
            const int index = (row & ParticleMask) * ParticleSize + (col & ParticleMask);

            if (tex->alpha[index] * s->rgba.a < threshold)
                continue;

            const int l = screen_limit(x0 + (col - .55f) * dx - 2, mister_width);
            const int r = screen_limit(x0 + (col + 1.55f) * dx + 3, mister_width);

            if (r <= l)
                continue;

            if (x2 == 0) y1 = lo;
            if (l < x1) x1 = l;
            if (r > x2) x2 = r;
            if (hi > y2) y2 = hi;
        }
    }

    if (x2 > x1) {
        glScissor(x1, mister_height - y2, x2 - x1, y2 - y1);
        rect(left, top, v->z, s->width, s->height);
    }

    glDisable(GL_SCISSOR_TEST);

    return true;
}

static void sprites(sfx_sprite *s, hal_matrix *world)
{
    glLoadIdentity();
    profile_stage(Sprites);
    glScalef(1,-1,-1);
    glDepthMask(GL_FALSE);
    for (;s;s=s->next) {
        hal_vec3 p={s->pos[0]/256.f,s->pos[1]/256.f,s->pos[2]/256.f},v;
        hal_mtx_TransformPoint(world,&p,&v);
        if (v.z<=0)
            continue;

        bind(texture(s->material));
        glColor4ubv(&s->rgba.r);

        if (bound && clip_particle(&surfaces[bound], s, &v))
            continue;

        rect(v.x-s->width*.5f,v.y-s->height*.5f,v.z,s->width,s->height);
    }

    profile_stage(Geometry);
}

static void nodes(hal_node *n,hal_matrix *parent)
{
    for (;n;n=n->next) {
        hal_matrix w;
        hal_mtx_Multiply(parent,&n->matrix,&w);
        float *r=w.rot;
        float mat[]={r[0],-r[3],-r[6],0,r[1],-r[4],-r[7],0,r[2],-r[5],-r[8],0,w.pos[0],-w.pos[1],-w.pos[2],1};
        for (hal_mesh *link=n->meshes;link;link=link->next) {
            hal_mesh *m=link->format&4 ? link->instance_of : link;
            if (!m)
                continue;
            glLoadMatrixf(mat);
            glDepthMask(!(m->format&0x20000));
            if ((m->format&0x40000) && !(m->format&0x80000000))
                glDisable(GL_DEPTH_TEST);
            else
                glEnable(GL_DEPTH_TEST);

            if ((m->format&0x10000) || fog_start<0)
                glDisable(GL_FOG);
            else
                glEnable(GL_FOG);

            if (m->format&0x80000000)
                terrain(m->list.tile);
            else if (m->format&0x40000000)
                sprites(m->list.sprite,&w);
            else if (m->vertices)
                faces(m);
        }
        if (n->child)
            nodes(n->child,&w);
    }
}

static void layers(layer *l,hal_view *v)
{
    glDisable(GL_DEPTH_TEST);
    glDisable(GL_FOG);
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    const float extra=next_level ? v->width*(horizontal_scale()-1.f)*.5f : 0;
    glOrthof(-extra,v->width+extra,v->height,0,-1,1);
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();
    filter=0;
    for (;l;l=l->next) {
        if (l->flags&2)
            glColor4ub(l->r,l->g,l->b,l->a);
        else
            glColor4ub(255,255,255,255);

        const float side=(l->flags&HudLeft) ? -extra : (l->flags&HudRight) ? extra : 0;
        const float stretch=(l->flags&HudWipe) ? horizontal_scale() : 1;
        for (int i=0;i<l->width*l->height;i++) {
            int id=texture(l->map[i]);
            if (!id)
                continue;
            bind(id);
            int x=(i%l->width)*surfaces[id].w;
            int y=(i/l->width)*surfaces[id].h;
            if (l->flags&16) {
                x=l->offsets[i].x;
                y=l->offsets[i].y;
            }
            rect(v->center_x+side+stretch*(l->x+x*l->scale_x),v->center_y+l->y+y*l->scale_y,0,
                 stretch*surfaces[id].w*l->scale_x,surfaces[id].h*l->scale_y);
        }
    }
}

bool hal_SetFog(uchar r,uchar g,uchar b,float start,float density)
{
    fog_color[0]=r/255.f;
    fog_color[1]=g/255.f;
    fog_color[2]=b/255.f;
    fog_color[3]=1;
    fog_end=density>0 ? start+32.f/density : 36;
    float option=video_options(&filter);
    fog_start=option<0 ? -1 : option>0 ? option*fog_end : start;
    return true;
}

bool hal_BeginFrame(void)
{
    profile_stage(Scene);
    glViewport(0,0,mister_width,mister_height);
    glDepthMask(GL_TRUE);
    glClearColor(.78f,.76f,.67f,1);
    glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);
    return true;
}

bool hal_DrawView(hal_view *v)
{
    profile_stage(Geometry);
    bound=-1;
    video_options(&filter);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA);
    glEnable(GL_ALPHA_TEST);
    glAlphaFunc(GL_GREATER,alpha_cutoff);
    glFogi(GL_FOG_MODE,GL_LINEAR);
    glFogfv(GL_FOG_COLOR,fog_color);
    glFogf(GL_FOG_START,fog_start);
    glFogf(GL_FOG_END,fog_end);
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    float y=v->near_clip*tan(v->fov*.008726646f);
    float x=y*4/3*horizontal_scale();
    focal_pixels = mister_height * .5f * v->near_clip / y;
    glFrustumf(-x,x,-y,y,v->near_clip,v->far_clip);
    glMatrixMode(GL_MODELVIEW);
    glEnableClientState(GL_VERTEX_ARRAY);
    glEnableClientState(GL_COLOR_ARRAY);
    glEnableClientState(GL_TEXTURE_COORD_ARRAY);
    glVertexPointer(3,GL_FLOAT,sizeof(DrawVertex),&vertices[0].point);
    glColorPointer(4,GL_UNSIGNED_BYTE,sizeof(DrawVertex),&vertices[0].color);
    glTexCoordPointer(2,GL_FLOAT,sizeof(DrawVertex),&vertices[0].u);

    nodes(v->nodes,&v->matrix);

    glDisableClientState(GL_TEXTURE_COORD_ARRAY);
    glDisableClientState(GL_COLOR_ARRAY);
    glDisableClientState(GL_VERTEX_ARRAY);
    if (v->front_layers) {
        profile_stage(Layers);
        layers(v->front_layers,v);
        profile_stage(Geometry);
    }
    glDisable(GL_ALPHA_TEST);
    glDisable(GL_FOG);
    return true;
}
