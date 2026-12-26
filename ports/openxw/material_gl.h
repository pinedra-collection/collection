// The light copy uses the same UVs as the shaded base. Use DECAL to
// preserve the base alpha and apply illumination independently of lighting.
enum { MAT_UNKNOWN, MAT_OPAQUE, MAT_MASK };
static void material_upload(const AeronTextureUploadDesc *d)
{
    AeronTexture *t=d->texture;
    const uint8_t *rgba=d->pixels;
    if (!rgba || !d->width || !d->height) { t->material=MAT_UNKNOWN; return; }
    if (!d->mip_level && (d->width!=t->w || d->height!=t->h)) {
        t->material=MAT_UNKNOWN;
        return;
    }
    // Derive eligibility once at upload. A cutout or translucent base
    // must keep its own depth and blend behavior, even at smaller mips.
    if (d->mip_level && t->material!=MAT_OPAQUE) return;
    unsigned zero=0, full=0, size=d->width*d->height;
    for (unsigned i=0; i<size; ++i) {
        uint8_t alpha=rgba[i*4+3];
        zero+=alpha==0;
        full+=alpha==255;
    }
    if (d->mip_level) {
        if (full!=size) t->material=MAT_UNKNOWN;
        return;
    }
    t->material=full==size ? MAT_OPAQUE :
        (zero && full && zero+full==size ? MAT_MASK : MAT_UNKNOWN);
}

int MaterialTextures(AeronRenderPass *pass, AeronTexture *light, AeronTexture *base)
{
    return pass->color->modern_height && !light->fbo && !base->fbo &&
        light->material==MAT_MASK && base->material==MAT_OPAQUE &&
        light->w==base->w && light->h==base->h && light->levels==base->levels;
}

static void material_uv(AeronRenderPass *pass, GLsizei stride, const float *uv)
{
    glTexCoordPointer(2,GL_FLOAT,stride,uv);
    if (pass->material_dual) {
        glClientActiveTexture(GL_TEXTURE1);
        glTexCoordPointer(2,GL_FLOAT,stride,uv);
        glClientActiveTexture(GL_TEXTURE0);
    }
}

void MaterialDraw(AeronRenderPass *pass, AeronTexture *light, AeronSampler *sampler,
                  uint32_t count, uint32_t first, int32_t base)
{
    glActiveTexture(GL_TEXTURE1);
    glEnable(GL_TEXTURE_2D);
    Aeron_BindTextureSampler(pass,AERON_SHADER_STAGE_FRAGMENT,1,light,sampler);
    glTexEnvi(GL_TEXTURE_ENV,GL_TEXTURE_ENV_MODE,GL_DECAL);
    glActiveTexture(GL_TEXTURE0);
    glClientActiveTexture(GL_TEXTURE1);
    glEnableClientState(GL_TEXTURE_COORD_ARRAY);
    glClientActiveTexture(GL_TEXTURE0);

    pass->material_dual=1;
    Aeron_DrawIndexed(pass,count,first,base);
    pass->material_dual=0;

    glClientActiveTexture(GL_TEXTURE1);
    glDisableClientState(GL_TEXTURE_COORD_ARRAY);
    glClientActiveTexture(GL_TEXTURE0);
    glActiveTexture(GL_TEXTURE1);
    glDisable(GL_TEXTURE_2D);
    glActiveTexture(GL_TEXTURE0);
}
