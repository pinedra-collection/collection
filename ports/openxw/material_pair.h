// Included from the build copy of Aeron's DX5 shim, before draw submission.
int MaterialTextures(AeronRenderPass *, AeronTexture *, AeronTexture *);
void MaterialDraw(AeronRenderPass *, AeronTexture *, AeronSampler *, uint32_t, uint32_t, int32_t);

static int MaterialPair(AeronRenderPass *pass, const D3DSceneSegment *s, const D3DSceneDraw *light)
{
    const D3DSceneDraw *base = light+1;
    const D3DRenderState *a = &light->state, *b = &base->state;
    if (!a->blend_enabled || b->blend_enabled || !a->alpha_test || !b->alpha_test ||
        !a->depth_write || !b->depth_write || a->depth_compare != b->depth_compare ||
        (a->depth_compare != AERON_COMPARE_GREATER && a->depth_compare != AERON_COMPARE_LESS) ||
        a->texture_blend != D3D_TEXBLEND_MODULATE || b->texture_blend != D3D_TEXBLEND_MODULATE ||
        light->sampler != base->sampler || light->vertex_offset != base->vertex_offset ||
        light->index_count != base->index_count || !light->index_count ||
        memcmp(&light->viewport, &base->viewport, sizeof base->viewport) ||
        !MaterialTextures(pass,light->texture,base->texture)) return 0;

    // Both engines expand each illuminated polygon into two triangle fans.
    // The light copy is white. Match every corner, including depth, inverse
    // W and UVs, without relying on a particular texture ID or draw size.
    for (uint32_t j=0; j<light->index_count; ++j) {
        uint32_t li = light->vertex_offset + s->indices[light->first_index+j];
        uint32_t bi = base->vertex_offset + s->indices[base->first_index+j];
        if (li>=s->vertex_count || bi>=s->vertex_count) return 0;
        const D3DGpuVertex *l=s->vertices+li, *v=s->vertices+bi;
        if (l->color[0]!=255 || l->color[1]!=255 || l->color[2]!=255 || l->color[3]!=255 ||
            v->color[3]!=255 || memcmp(l->screen,v->screen,sizeof l->screen) ||
            memcmp(l->texcoord,v->texcoord,sizeof l->texcoord)) return 0;
    }
    return 1;
}
