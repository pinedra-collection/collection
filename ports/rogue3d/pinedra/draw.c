#include "rs3d_decls.h"
#include "pinedra_gl.h"
#include "video.h"

enum { ParticleSize = 16, ParticleMask = ParticleSize - 1 };
enum { WrapV = 0x100, WrapU = 0x200, AlphaMap8 = 0x400, AlphaMap4 = 0x800 };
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
int cockpit_radar_drawn;
static int bloom, cool_lasers, sharp_reticle;
extern float video_options(int *filter, int *bloom, int *cool_lasers, int *sharp_reticle);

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
    uchar *opacity = NULL;

    if ((format & (AlphaMap4 | AlphaMap8)) && tex->data[1])
    {
        const int packed = (format & AlphaMap4) != 0;

        // The HAL expander writes whole blocks, including both nibbles of packed maps.
        if (shift <= 10 && !(w % (1u << (shift + packed))) && !(h % (1u << shift)))
            opacity = hal_ExpandAlphaMap(tex->data[1], w, h, shift, packed ? 1 : 2);
    }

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

        if (opacity)
            c.a = opacity[i];
        if ((format&0x4000) && key && c.r==key->r && c.g==key->g && c.b==key->b)
            c.a=0;
        pixels[i]=c;
    }

    if (opacity)
        gsys_free(opacity);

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
        const int wrap = next_level && !(name && !strncmp(name, "sky", 3)) ? format : 0;
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, wrap & WrapU ? GL_REPEAT : GL_CLAMP_TO_EDGE);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, wrap & WrapV ? GL_REPEAT : GL_CLAMP_TO_EDGE);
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

static void faces(hal_mesh *m, bool cockpit)
{
    int primitive = 0;
    int count = 0;
    bool culling = false;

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

            const bool cull = cockpit && !(flags & 0x80);
            if (primitive != n || bound != id || count + n > VertexLimit || culling != cull) {
                if (count)
                    glDrawArrays(primitive == 4 ? GL_QUADS : GL_TRIANGLES, 0, count);

                if (culling != cull) {
                    if (cull)
                        glEnable(GL_CULL_FACE);
                    else
                        glDisable(GL_CULL_FACE);
                    culling = cull;
                }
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
    if (culling)
        glDisable(GL_CULL_FACE);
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

typedef struct {
    hal_vec3 start, end;
    float radius;
    hal_rgba color;
    int hue;
} Halo;

enum { HaloLimit = 96, HaloSize = 32 };
static Halo halos[HaloLimit];
static int halo_count;
static GLuint halo_texture;
static hal_mesh *exhaust[2];

enum { Red, Green, Ion, Amber, BeamColors, BeamRows = BeamColors * 2, BeamWidth = 64, BeamHeight = 32 };
static const hal_rgba hues[BeamColors] = {{255,26,38,255}, {30,255,68,255}, {50,135,255,255}, {255,148,34,255}};
static Halo beams[HaloLimit];
static int beam_count;
static GLuint beam_texture;

static float saturate(float value)
{
    return __builtin_fminf(1, __builtin_fmaxf(0, value));
}

// A white core with a colored shoulder stays visible against both sky and terrain.
static void bind_beams(void)
{
    if (beam_texture) {
        glBindTexture(GL_TEXTURE_2D, beam_texture);
        return;
    }

    static hal_rgba pixels[BeamRows * BeamHeight * BeamWidth];

    for (int k = 0; k < BeamRows; ++k) {
        const hal_rgba hue = hues[k % BeamColors];
        const bool plume = k >= BeamColors;

        for (int j = 0; j < BeamHeight; ++j) {
            const float y = (2*j + 1.f) / BeamHeight - 1;

            for (int i = 0; i < BeamWidth; ++i) {
                const float x = (i + .5f) / BeamWidth;
                const float cap = __builtin_fmaxf(0, (x - .77f) / .22f);
                const float width = .33f + .67f * x;
                const float d = __builtin_sqrtf(y*y / (width*width) + cap*cap);
                float core = saturate((.45f - d) * 8) * saturate((x - .06f) * 3.5f);
                float opacity = saturate((1 - d) * 2.6f) * saturate(x * 3.5f);

                if (plume) {
                    const float taper = x * x * (3 - 2*x);
                    const float radial = saturate(1 - d*d);
                    core = radial * radial * taper * .95f;
                    opacity = radial * radial * taper;
                }

                pixels[(k * BeamHeight + j) * BeamWidth + i] = (hal_rgba){
                    hue.r + (255 - hue.r) * core, hue.g + (255 - hue.g) * core,
                    hue.b + (255 - hue.b) * core, 255 * opacity
                };
            }
        }
    }

    glGenTextures(1, &beam_texture);
    glBindTexture(GL_TEXTURE_2D, beam_texture);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, BeamWidth, BeamHeight * BeamRows, 0, GL_RGBA, GL_UNSIGNED_BYTE, pixels);
}

static void add_beam(hal_vec3 tail, hal_vec3 head, float radius, int hue, uchar opacity)
{
    beams[beam_count++] = (Halo){tail, head, radius, {255,255,255,opacity}, hue};
}

static hal_vec3 nozzle_point(const hal_vec3s *v, hal_matrix *world)
{
    hal_vec3 center = {0}, point;

    for (int j = 0; j < 4; ++j) {
        center.x += v[j].x / 1024.f;
        center.y += v[j].y / 1024.f;
        center.z += v[j].z / 1024.f;
    }

    hal_mtx_TransformPoint(world, &center, &point);
    return point;
}

// The animated tips come first, followed by the fixed rings in reverse order on the X-wing.
static bool exhaust_beams(hal_mesh *m, hal_matrix *world)
{
    if ((m->vertex_num != 8 && m->vertex_num != 16) || beam_count > HaloLimit - 2)
        return false;

    const hal_vec3s *v = m->vertices;
    const int count = m->vertex_num / 8;
    const int hue = current_game.Craft == 8 ? Ion : current_game.Craft == 2 ? Amber : Red;
    const float boost = current_game.Craft == 8 ? (players[0].craft.speed - 3) * .75f : (trails_length - 1) * 4;

    for (int i = 0; i < count; ++i) {
        const int ring = current_game.Craft == 0 ? count - i - 1 : i;
        const hal_vec3s *base = v + 4*(count + ring);
        hal_vec3 tip = nozzle_point(v + 4*i, world);
        hal_vec3 nozzle = nozzle_point(base, world);
        hal_vec3 corner = {base->x/256.f, base->y/256.f, base->z/256.f}, edge;
        hal_mtx_TransformPoint(world, &corner, &edge);
        const float dx = nozzle.x - edge.x, dy = nozzle.y - edge.y, dz = nozzle.z - edge.z;
        const float radius = __builtin_sqrtf(dx*dx + dy*dy + dz*dz) * (1.8f + .3f * saturate(boost));

        nozzle.z -= .25f * radius;
        const float stretch = .36f * saturate(boost);
        tip.x += (tip.x - nozzle.x) * stretch;
        tip.y += (tip.y - nozzle.y) * stretch;
        tip.z += (tip.z - nozzle.z) * stretch;
        add_beam(tip, nozzle, radius, BeamColors + hue, 255);

        if (bloom && halo_count < HaloLimit) {
            hal_rgba glow = hues[hue];
            glow.a = (bloom == 2 ? 114 : 72) + 52 * saturate(boost);
            halos[halo_count++] = (Halo){tip, nozzle, radius*2.7f, glow};
        }
    }

    return true;
}

enum { LightLimit = 64 };
static struct {
    hal_mesh *mesh;
    float matrix[16];
} lights[LightLimit];
static int light_count;

static bool is_trail(const hal_mesh *m)
{
    if (m->format != sfx_trail_mesh.mesh.format || !m->list.face || !m->list.face->face_num)
        return false;

    const hal_quad_gouraud *q = m->list.face->faces;
    const hal_quad_gouraud *trail_quad = sfx_trail_mesh.quads;
    return q->mode == trail_quad->mode && q->flags == trail_quad->flags && q->material == trail_quad->material;
}

// Trails are linked ahead of the ship. Blend them over the scene without occluding the nozzle or other trails.
static void draw_lights(void)
{
    if (!light_count)
        return;

    glEnable(GL_DEPTH_TEST);
    glDepthMask(GL_FALSE);
    glDisable(GL_FOG);
    glDisable(GL_ALPHA_TEST);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE);

    for (int i = 0; i < light_count; ++i) {
        glLoadMatrixf(lights[i].matrix);
        faces(lights[i].mesh, false);
    }

    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glEnable(GL_ALPHA_TEST);
}

static void falcon_halos(hal_mesh *m, hal_matrix *world)
{
    if (m->vertex_num != 15 || halo_count > HaloLimit - 4)
        return;

    const hal_vec3s *v = m->vertices;
    const float boost = saturate((players[0].craft.speed - 3) * .75f);
    const uchar power = (bloom == 2 ? 157 : 107) + 85 * boost;
    const float scale = __builtin_sqrtf(world->rot[0]*world->rot[0] + world->rot[3]*world->rot[3] + world->rot[6]*world->rot[6]);
    const float width = scale * 5.2f * (1 + .45f * boost);
    hal_vec3 arc[5];

    for (int i = 0; i < 5; ++i) {
        hal_vec3 center = {v[i].x / 256.f, v[i].y / 256.f, v[i].z / 256.f};
        hal_mtx_TransformPoint(world, &center, &arc[i]);
        arc[i].z -= .18f * width;

        if (i)
            halos[halo_count++] = (Halo){arc[i],arc[i > 2 ? i-2 : 0],width,{63,126,255,power}};
    }
}

static void engine_halos(hal_mesh *m, hal_matrix *world)
{
    const hal_vec3s *points = m->vertices;
    const float boost = __builtin_fminf(1, __builtin_fmaxf(0, (trails_length - 1) * 4.f));
    const uchar power = (bloom == 2 ? 145 : 88) + 99 * boost;
    const hal_rgba tint = current_game.Craft == 2 ? (hal_rgba){255,151,64,power} : (hal_rgba){255,76,108,power};
    const uint *face = m->list.face->faces;

    for (unsigned i = 0; i < m->list.face->face_num && halo_count < HaloLimit; ++i) {
        const ushort *vi = (const ushort *)(face + ((face[1] >> 18) & 63));
        const bool hidden = (face[0] & 256) != 0;
        face += (face[1] >> 24) & 63;

        if (hidden)
            continue;

        hal_vec3 center = {0}, pos, edge;

        for (int j = 0; j < 4; ++j) {
            center.x += points[vi[j]].x / 1024.f;
            center.y += points[vi[j]].y / 1024.f;
            center.z += points[vi[j]].z / 1024.f;
        }

        const hal_vec3s v = points[vi[0]];
        hal_vec3 corner = {v.x / 256.f, v.y / 256.f, v.z / 256.f};
        hal_mtx_TransformPoint(world, &center, &pos);
        hal_mtx_TransformPoint(world, &corner, &edge);
        const float dx = pos.x - edge.x, dy = pos.y - edge.y, dz = pos.z - edge.z;
        const float radius = __builtin_sqrtf(dx*dx + dy*dy + dz*dz);
        // Keep the glow in front of the nozzle.
        pos.z -= 1.15f * radius;
        halos[halo_count++] = (Halo){pos, pos, radius * (1.55f + .3f * boost), tint};

        if (halo_count < HaloLimit)
            halos[halo_count++] = (Halo){pos, pos, radius * .62f, {255,217,204, power + 10}};
    }
}

// Player and AI shots share models, but switch detail levels at different distances.
static int laser_hue(const hal_mesh *mesh)
{
    static const int types[] = {[Red] = 0, [Green] = 2, [Ion] = 12};

    for (unsigned hue = 0; hue < sizeof types / sizeof types[0]; ++hue) {
        const hob_object *model = wpn_models[types[hue]];

        if (!model)
            continue;

        for (unsigned lod = 0; lod < sizeof model->mesh_lists / sizeof model->mesh_lists[0]; ++lod) {
            const hob_mesh_list *list = model->mesh_lists[lod];

            if (!list)
                break;

            if (list->meshes[0] == mesh)
                return hue;
        }
    }

    return -1;
}

static bool collect_laser(const hal_mesh *mesh, hal_matrix *world)
{
    const int hue = laser_hue(mesh);

    if (hue < 0 || beam_count >= HaloLimit - 4)
        return false;

    hal_vec3 tail = {0,0,-.66f}, head = {0,0,.29f}, side = {.046f,0,0};
    hal_vec3 a, b, edge;
    hal_mtx_TransformPoint(world, &tail, &a);
    hal_mtx_TransformPoint(world, &head, &b);
    hal_mtx_TransformPoint(world, &side, &edge);

    if (a.z <= 0 || b.z <= 0)
        return false;

    const float dx = edge.x - world->pos[0], dy = edge.y - world->pos[1], dz = edge.z - world->pos[2];
    const float radius = __builtin_sqrtf(dx*dx + dy*dy + dz*dz);
    const float pixel = __builtin_fminf(a.z, b.z) / focal_pixels;
    const float pixels = radius / pixel;

    if (pixels <= .10f)
        return true;

    // Keep a bright center on narrow bolts and fade out subpixel shots.
    const float size = __builtin_fmaxf(radius, 1.85f * pixel);
    const float visibility = saturate((pixels - .10f) * 2.5f);
    add_beam(a, b, size, hue, 255 * visibility);

    return true;
}

static void collect_engine_glow(hal_mesh *m, hal_matrix *world)
{
    for (int i = 0; i < trails_num_glows; ++i) {
        if (m == trails_glow_snodes[i]->fn) {
            engine_halos(m, world);
            return;
        }
    }
}

static void bind_halo(void)
{
    if (!halo_texture) {
        hal_rgba pixels[HaloSize * HaloSize];

        for (int i = 0; i < HaloSize * HaloSize; ++i) {
            const float x = (2 * (i % HaloSize) + 1.f) / HaloSize - 1;
            const float y = (2 * (i / HaloSize) + 1.f) / HaloSize - 1;
            const float f = __builtin_fmaxf(0, 1 - __builtin_sqrtf(x*x + y*y));
            pixels[i] = (hal_rgba){255,255,255,255 * f * f};
        }

        glGenTextures(1, &halo_texture);
        glBindTexture(GL_TEXTURE_2D, halo_texture);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, HaloSize, HaloSize, 0, GL_RGBA, GL_UNSIGNED_BYTE, pixels);
    } else {
        glBindTexture(GL_TEXTURE_2D, halo_texture);
    }
}

static void draw_streaks(const Halo *items, int count, bool beam)
{
    glBegin(GL_QUADS);
    for (int i = 0; i < count; ++i) {
        const Halo *h = &items[i];
        const hal_vec3 a = h->start, b = h->end;

        if (a.z <= 0 || b.z <= 0)
            continue;

        const float depth = __builtin_fminf(a.z, b.z);
        const float radius = __builtin_fminf(h->radius, .12f * depth);

        if (radius * focal_pixels < 1.5f * depth)
            continue;

        const float dx = b.x * a.z - a.x * b.z, dy = b.y * a.z - a.y * b.z;
        const float len = __builtin_sqrtf(dx*dx + dy*dy);
        const float u = len > 0 ? radius * dx / len : radius;
        const float v = len > 0 ? radius * dy / len : 0;
        const float top = beam ? (float)h->hue / BeamRows : 0;
        const float bottom = beam ? top + 1.f / BeamRows : 1;
        glColor4ubv(&h->color.r);
        glTexCoord2f(0,top);
        glVertex3f(a.x-u+v, a.y-v-u, a.z);
        glTexCoord2f(1,top);
        glVertex3f(b.x+u+v, b.y+v-u, b.z);
        glTexCoord2f(1,bottom);
        glVertex3f(b.x+u-v, b.y+v+u, b.z);
        glTexCoord2f(0,bottom);
        glVertex3f(a.x-u-v, a.y-v+u, a.z);
    }
    glEnd();
}

static void draw_halos(void)
{
    if (!halo_count && !beam_count)
        return;

    bound = -1;
    glEnable(GL_TEXTURE_2D);
    glLoadIdentity();
    glScalef(1,-1,-1);
    glEnable(GL_DEPTH_TEST);
    glDepthMask(GL_FALSE);
    glDisable(GL_FOG);
    glDisable(GL_ALPHA_TEST);

    if (beam_count) {
        bind_beams();
        draw_streaks(beams, beam_count, true);
    }

    if (halo_count) {
        bind_halo();
        glBlendFunc(GL_SRC_ALPHA, GL_ONE);
        draw_streaks(halos, halo_count, false);
        glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    }

    glEnable(GL_ALPHA_TEST);
}

// Cockpit counters are transparent quads embedded in the panel, separate from the HUD layers.
static struct {
    hal_mesh *mesh;
    float matrix[16];
} digits[4];
static int digit_count;

static void nodes(hal_node *n,hal_matrix *parent, bool cockpit, hal_node *radar)
{
    for (;n;n=n->next) {
        if (n == radar)
            continue;
        hal_matrix w;
        hal_mtx_Multiply(parent,&n->matrix,&w);
        float *r=w.rot;
        float mat[]={r[0],-r[3],-r[6],0,r[1],-r[4],-r[7],0,r[2],-r[5],-r[8],0,w.pos[0],-w.pos[1],-w.pos[2],1};
        for (hal_mesh *link=n->meshes;link;link=link->next) {
            hal_mesh *m=link->format&4 ? link->instance_of : link;
            if (!m)
                continue;

            if (cockpit && digit_count < 4 && m->vertex_num == 4 && (m->format & 0xc0020000) == 0x20000 &&
                m->list.face && m->list.face->face_num == 1 && m->list.face->faces &&
                (*(uint *)m->list.face->faces & GaugeDigit)) {
                digits[digit_count].mesh = m;
                memcpy(digits[digit_count].matrix, mat, sizeof(mat));
                ++digit_count;
                continue;
            }

            // Simple shot instances have one mesh. Only the nearest LOD carries the no-fog flag.
            if (cool_lasers && next_level && !cockpit && (link->format & 4) && !link->prev && !link->next && collect_laser(m, &w))
                continue;

            const bool engine = m == exhaust[0] || m == exhaust[1];
            if (engine && exhaust_beams(m, &w))
                continue;

            if (light_count < LightLimit && (engine || (next_level && is_trail(m)))) {
                lights[light_count].mesh = m;
                memcpy(lights[light_count].matrix, mat, sizeof(mat));
                ++light_count;

                if (bloom && m == exhaust[0] && current_game.Craft == 5)
                    falcon_halos(m, &w);

                continue;
            }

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
            else if (m->vertices) {
                if (next_level && !cockpit && bloom && (m->format & 0x10000))
                    collect_engine_glow(m, &w);

                faces(m, cockpit);
            }
        }
        if (n->child)
            nodes(n->child,&w, cockpit, radar);
    }
}

// Match the game's weapon overlay order. The two projections move independently.
enum { Sight, Tracker, BombSight, LockRing, LockLeft, LockRight, LockTop, LockBottom, HomingSight, HomingTracker, SightCount };

static float ring_distance(float x, float y, float rx, float ry)
{
    const float u = x / rx;
    const float v = y / ry;
    return __builtin_fabsf(__builtin_sqrtf(u*u + v*v) - 1) * ry;
}

static float arrow_distance(float x, float y, float length, float half_width)
{
    const float base = __builtin_fmaxf(__builtin_fabsf(x - length), y - half_width);
    const float edge = __builtin_fmaxf(__builtin_fabsf(y - x * half_width / length) * .8f, x - length);
    return __builtin_fminf(base, edge);
}

static float sight_distance(int kind, float dx, float dy)
{
    const float stroke_scale = .75f;
    const float x = __builtin_fabsf(dx);
    const float y = __builtin_fabsf(dy);

    switch (kind) {
    case Sight:
    case HomingSight: {
        const float side = __builtin_fmaxf(12 - x, y);
        const float top = kind == Sight ? __builtin_fabsf(y - 11.6f) - 1.4f : 12 - y;
        const float ticks = __builtin_fminf(side, __builtin_fmaxf(top, x));
        const float ring = kind == Sight ? ring_distance(x, y, 14.5f, 11.6f) :
            __builtin_fabsf(x + y + .012f * (x-y) * (x-y) - 17.25f) * .7071f;
        return __builtin_fminf(ring, ticks) - .42f * stroke_scale;
    }
    case Tracker:
    case HomingTracker: {
        const float tick = __builtin_fmaxf(2.6f - x, __builtin_fabsf(x - y - 1) * .7071f);
        const float ring = kind == Tracker ? ring_distance(x, y, 6.5f, 5.5f) :
            __builtin_fabsf(.52f * x + y - 4.1f) * .89f;
        return __builtin_fminf(ring, tick) - .36f * stroke_scale;
    }
    case BombSight:
        return __builtin_fminf(arrow_distance(x - 1, y, 8.3f, 5), arrow_distance(y - 1, x, 6.5f, 5)) - .4f * stroke_scale;
    case LockRing:
        return ring_distance(x, y, 7.5f, 6.3f) - .35f * stroke_scale;
    case LockLeft:
    case LockRight:
        return arrow_distance((kind == LockLeft ? -dx : dx) + .5f, y, 7.8f, 5.2f) - .38f * stroke_scale;
    default:
        return arrow_distance((kind == LockTop ? -dy : dy) + 2, x, 5, 5) - .38f * stroke_scale;
    }
}

static bool bind_sight(const layer *l, const Surface *s)
{
    static GLuint masks[SightCount];
    int kind = 0;
    while (kind < SightCount && l != &weapons2_vars[0].layers[kind] && l != &weapons2_vars[1].layers[kind])
        ++kind;

    if (kind == SightCount || s->w > 32 || s->h > 32)
        return false;

    bound = -1;
    glEnable(GL_TEXTURE_2D);
    if (!masks[kind]) {
        enum { Scale = 4 };
        static hal_rgba pixels[32 * Scale * 32 * Scale];
        const int width = s->w * Scale;
        const int height = s->h * Scale;

        for (int j = 0; j < height; ++j) {
            for (int i = 0; i < width; ++i) {
                const float x = (i + .5f - width * .5f) / Scale;
                const float y = (j + .5f - height * .5f) / Scale;
                const float coverage = saturate(.5f - sight_distance(kind, x, y) * 2.5f);
                // Keep transparent texels white so linear filtering never adds a dark rim.
                pixels[j * width + i] = (hal_rgba){255, 255, 255, 255 * coverage};
            }
        }

        glGenTextures(1, &masks[kind]);
        glBindTexture(GL_TEXTURE_2D, masks[kind]);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, width, height, 0, GL_RGBA, GL_UNSIGNED_BYTE, pixels);
    } else {
        glBindTexture(GL_TEXTURE_2D, masks[kind]);
    }

    if (kind == Sight || kind == Tracker) {
        const int alpha = l->a * 160 / 100;
        glColor4ub(l->r, l->g, l->b, alpha > 255 ? 255 : alpha);
    }

    return true;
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
            if (!sharp_reticle || !next_level || l->width != 1 || l->height != 1 || !bind_sight(l, &surfaces[id]))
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
    float option=video_options(&filter, &bloom, &cool_lasers, &sharp_reticle);
    fog_start=option<0 ? -1 : option>0 ? option*fog_end : start;
    return true;
}

bool hal_BeginFrame(void)
{
    cockpit_radar_drawn = 0;
    profile_stage(Scene);
    glViewport(0,0,mister_width,mister_height);
    glDepthMask(GL_TRUE);
    glClearColor(hal_clear_rgb.r / 255.f, hal_clear_rgb.g / 255.f, hal_clear_rgb.b / 255.f, 1);
    glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);
    return true;
}

bool hal_DrawView(hal_view *v)
{
    profile_stage(Geometry);
    bound=-1;
    video_options(&filter, &bloom, &cool_lasers, &sharp_reticle);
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

    // The cockpit pass has different clip planes. Retain the world color only.
    const bool cockpit = hal_clear_enable && hal_clear_depth && !hal_clear_color;
    hal_node *radar = NULL;
    if (cockpit) {
        glDepthMask(GL_TRUE);
        glClear(GL_DEPTH_BUFFER_BIT);
        glFrontFace(GL_CCW);
        if (radar_current) {
            for (hal_node *n = v->nodes; n; n = n->next)
                if (n == &radar_current->part)
                    radar = n;
        }
    }

    beam_count = 0;
    halo_count = 0;
    light_count = 0;
    digit_count = 0;

    for (int i = 0; i < 2; ++i) {
        hob_snode *eng = NULL;

        if (next_level && !cockpit && players[0].active && players[0].craft.inst)
            eng = object_FindSNode(players[0].craft.inst, i ? "eng_b" : "eng_a");

        exhaust[i] = eng ? eng->fn : NULL;
    }

    nodes(v->nodes,&v->matrix,cockpit,radar);
    draw_lights();

    if (digit_count) {
        glDisable(GL_FOG);
        glDepthMask(GL_FALSE);
        glDisable(GL_DEPTH_TEST);
        for (int i = 0; i < digit_count; ++i) {
            glLoadMatrixf(digits[i].matrix);
            faces(digits[i].mesh, false);
        }
    }

    // The game queues the transparent radar separately from the opaque panel.
    if (radar) {
        cockpit_radar_drawn = 1;
        hal_node overlay = *radar;
        overlay.next = NULL;
        nodes(&overlay, &v->matrix, false, NULL);
    }

    glDisableClientState(GL_TEXTURE_COORD_ARRAY);
    glDisableClientState(GL_COLOR_ARRAY);
    glDisableClientState(GL_VERTEX_ARRAY);
    draw_halos();
    if (v->front_layers) {
        profile_stage(Layers);
        layers(v->front_layers,v);
        profile_stage(Geometry);
    }
    glDisable(GL_ALPHA_TEST);
    glDisable(GL_FOG);
    return true;
}
