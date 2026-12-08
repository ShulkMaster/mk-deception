#include "libmkparticle/gc_2d.h"
#include "libmkparticle/gc_state.h"
#include "dolphin/gx.h"
#include "dolphin/gx/GXVert.h"
#include "platform/display_metrics.h"
#include "rw/dltextur.h"
#include "runtime/cstring.h"
#include "rw/rwcore_types.h"

int native2d_init(int pool_size) {
    return 1;
}

void native2d_begin_render(void) {}

void native2d_end_render(void) {}

void native2d_set_renderstate(void) {
    GXClearVtxDesc();
    GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_POS, GX_POS_XY, GX_S16, 0);
    GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_CLR0, GX_CLR_RGBA, GX_RGBA8, 0);
    GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_TEX0, GX_TEX_ST, GX_F32, 0);
    GXSetVtxDesc(GX_VA_CLR0, GX_DIRECT);
    GXSetVtxDesc(GX_VA_POS, GX_DIRECT);
    GXSetVtxDesc(GX_VA_TEX0, GX_DIRECT);
    GXSetNumChans(1);
    disable_vertex_lights();
    apply_texture_with_alphamap();
    save_projection_matrix();
    set_2d_projection();
    set_2d_position(0, 0);
}

void native2d_reset_renderstate(void) {
    restore_projection_matrix();
    reset_tev_stages();
}

void native2d_draw(Pfx2dObj* obj) {
    if (obj->alpha_texture != 0) {
        GXSetNumTevStages(2);
        _rwDlTextureSet(obj->alpha_texture, 1);
    } else {
        GXSetNumTevStages(1);
    }
    _rwDlTextureSet(obj->texture, 0);

    GXBegin(0x80, GX_VTXFMT0, 4);

    GXPosition2s16(obj->gpu[0].x, obj->gpu[0].y);
    GXColor1u32(obj->gpu[0].color);
    GXTexCoord2f32(obj->gpu[0].u, obj->gpu[0].v);
    GXPosition2s16(obj->gpu[1].x, obj->gpu[1].y);
    GXColor1u32(obj->gpu[1].color);
    GXTexCoord2f32(obj->gpu[1].u, obj->gpu[1].v);
    GXPosition2s16(obj->gpu[2].x, obj->gpu[2].y);
    GXColor1u32(obj->gpu[2].color);
    GXTexCoord2f32(obj->gpu[2].u, obj->gpu[2].v);
    GXPosition2s16(obj->gpu[3].x, obj->gpu[3].y);
    GXColor1u32(obj->gpu[3].color);
    GXTexCoord2f32(obj->gpu[3].u, obj->gpu[3].v);
}

void native2d_instance_geometry(Pfx2dObj* obj) {
    float u_scale;
    float v_scale;
    float inv_w;
    float inv_h;
    float tex_w;
    float tex_h;
    float half;
    int i;
    Pfx2dGpuVtx* gpu_base;
    RwRaster* raster;

    raster = obj->texture->raster;
    tex_w = raster->originalWidth;
    tex_h = raster->originalHeight;

    inv_w = 1.0f / tex_w;
    inv_h = 1.0f / tex_h;
    gpu_base = obj->gpu;
    u_scale = tex_w - 1.0f;
    v_scale = tex_h - 1.0f;
    half = 0.5f;

    for (i = 0; i < 4; i++) {
        float fy = (float)screen_height - ((float)obj->y + obj->scale_y * obj->verts[i].y);

        float fx = (float)obj->x + obj->scale_x * obj->verts[i].x;

        gpu_base[i].x = fx;
        gpu_base[i].y = fy;

        gpu_base[i].u = inv_w * (half + u_scale * obj->verts[i].u);

        gpu_base[i].v = inv_h * (half + v_scale * (1.0f - obj->verts[i].v));

        gpu_base[i].rgba[0] = obj->verts[i].r;
        gpu_base[i].rgba[1] = obj->verts[i].g;
        gpu_base[i].rgba[2] = obj->verts[i].b;
        gpu_base[i].rgba[3] = obj->verts[i].a;

    }
}

void native2d_init_object(Pfx2dObj* obj) {
    memset(obj->gpu, 0,
           RW_OFFSET_OF(Pfx2dObj, padB8) - RW_OFFSET_OF(Pfx2dObj, gpu));
}
