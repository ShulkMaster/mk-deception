#include "libmkparticle/gc_font.h"
#include "libmkparticle/gc_state.h"
#include "libmkparticle/texture_bridge.h"
#include "dolphin/types.h"
#include "dolphin/gx.h"
#include "dolphin/gx/GXVert.h"
#include "dolphin/os/OSCache.h"
#include "math/gxQuat.h"

#include "platform/display_metrics.h"

static void set_vertex_format(void);

int nativefont_system_init(void) {
    return 1;
}

int nativefont_estimate_geometry_size(int glyph_count) {
    int size;

    size = glyph_count * 0x30;
    size += glyph_count * 3;
    return size + 0x80;
}

static int fn_stub1(const char* text) {
    return 0;
}

static float fn_stub2(float x) {
    return (int)(0.5f + x);
}

static const unsigned int alignment_mask = 0xFFFFFFE0u;

static int fn_stub3(PfxFontInstance* inst) {
    inst->size &= alignment_mask;
    return 0;
}

void nativefont_string_render(PfxFontString* ctx, float x, float y) {
    PfxFontInstance* inst;
    Mtx pos;
    GXColor mat;
    ScreenColor_t* color;
    PfxMatrix* src;

    inst = &ctx->instance0;
    pfxaux_upload_texture(ctx->face);

    while (inst != 0) {
        color = &inst->color;
        mat.r = color->r;
        mat.g = color->g;
        mat.b = color->b;
        mat.a = color->a;
        GXSetChanMatColor(4, mat);

        src = ctx->transform;
        pos[0][0] = src->elements[0][0];
        pos[0][1] = src->elements[0][1];
        pos[0][2] = src->elements[0][2];
        pos[1][0] = src->elements[1][0];
        pos[1][1] = src->elements[1][1];
        pos[1][2] = src->elements[1][2];
        pos[2][0] = src->elements[2][0];
        pos[2][1] = src->elements[2][1];
        pos[2][2] = src->elements[2][2];
        pos[0][3] = (int)(0.5f + (src->elements[3][0] + x));
        pos[1][3] = (int)(0.5f + (src->elements[3][1] + ((float)screen_height - y)));
        pos[2][3] = 0.0f;

        GXLoadPosMtxImm(pos, 0);
        GXCallDisplayList(inst->dl, inst->dl_size);
        inst = inst->next;
    }
}

static void set_vertex_format(void) {
    GXClearVtxDesc();
    GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_POS, GX_POS_XY, GX_S16, 1);
    GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_TEX0, GX_TEX_ST, GX_F32, 0);
    GXSetVtxDesc(GX_VA_POS, GX_DIRECT);
    GXSetVtxDesc(GX_VA_TEX0, GX_DIRECT);
}

void nativefont_instance_lock(PfxFontInstance* inst) {
    if (inst == 0) {
        return;
    }
    if (inst->locked != 0) {
        return;
    }

    inst->locked = 1;
    inst->dl = (void*)(((uptr)inst->verts + 0x20) & ~(uptr)0x1F);
    inst->size = (unsigned int)inst->verts_bytes - 0x60u;
    inst->size = inst->size + 0x1Fu;
    inst->size &= alignment_mask;
    inst->size = inst->size + 0x20u;

    DCInvalidateRange(inst->dl, inst->size);
    set_vertex_format();
    GXBeginDisplayList(inst->dl, inst->size);
    GXResetWriteGatherPipe();
}

void nativefont_instance_unlock(PfxFontInstance* inst) {
    if (inst == 0) {
        return;
    }

    inst->locked = 0;
    inst->dl_size = GXEndDisplayList();
    DCFlushRange(inst->dl, inst->size);
}

void nativefont_instance_addglyph(PfxFontString* ctx, PfxFontInstance* inst,
                                  NativeFontQuad* quad) {
    if (quad == 0 || inst->locked == 0) {
        return;
    }

    GXBegin(0x80, GX_VTXFMT0, 4);

    GXPosition2s16((short)quad->x0 << 1, (short)quad->y1 << 1);
    GXTexCoord2f32(quad->u0, quad->v1);

    GXPosition2s16((short)quad->x0 << 1, (short)quad->y0 << 1);
    GXTexCoord2f32(quad->u0, quad->v0);

    GXPosition2s16((short)quad->x1 << 1, (short)quad->y0 << 1);
    GXTexCoord2f32(quad->u1, quad->v0);

    GXPosition2s16((short)quad->x1 << 1, (short)quad->y1 << 1);
    GXTexCoord2f32(quad->u1, quad->v1);
}

void nativefont_end_render(void) {
    restore_projection_matrix();
}

void nativefont_begin_render(void) {
    set_vertex_format();
    disable_vertex_lights();
    GXSetChanCtrl(4, 0, 1, 0, 0, 0, 2);
    GXSetNumChans(1);
    apply_single_texture();
    save_projection_matrix();
    set_2d_projection();
}

void nativefont_string_cleanup(PfxFontString* ctx) {
}

void pfxfont_release_delayed_vertex_buffers(void) {}
