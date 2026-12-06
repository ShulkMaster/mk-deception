/* BUILD: -inline off: retail bl apply_single_texture from alphamap (no inline). -use_lmw_stmw +
 * scheduling off: xoris i2f / thin GX wrappers. */

#include "libmkparticle/gc_state.h"
#include "dolphin/gx.h"
#include "dolphin/mtx.h"
#include "platform/display_metrics.h"
#include "rw/alphapass.h"

static Mtx posMatrix = {
    {1.0f, 0.0f, 0.0f, 0.0f},
    {0.0f, 1.0f, 0.0f, 0.0f},
    {0.0f, 0.0f, -1.0f, 0.0f},
};

static float old_projection_matrix[7];

#pragma scheduling off

void disable_vertex_lights(void) {
    GXSetChanCtrl(4, 0, 1, 1, 0, 0, 2);
    GXSetChanCtrl(5, 0, 0, 0, 0, 0, 2);
}

void set_2d_projection(void) {
    Mtx44 ortho;

    C_MTXOrtho(ortho, 0.0f, screen_height, 0.0f, screen_width, 0.0f, 1.0f);
    GXSetProjection(ortho, 1);
}

void set_2d_position(int x, int y) {
    posMatrix[0][3] = x;
    posMatrix[1][3] = y;
    GXLoadPosMtxImm(posMatrix, 0);
}

void save_projection_matrix(void) {
    GXGetProjectionv(old_projection_matrix);
}

void restore_projection_matrix(void) {
    GXSetProjectionv(old_projection_matrix);
}

void apply_single_texture(void) {
    GXSetNumTevStages(1);
    GXSetNumTexGens(1);
    GXSetTexCoordGen2(GX_TEXCOORD0, GX_TG_MTX2x4, GX_TG_TEX0, 0x3C, 0, 0x7D);
    GXSetTevOrder(0, GX_TEXCOORD0, GX_TEXMAP0, 4);
    GXSetTevOp(0, 0);
}

void apply_texture_with_alphamap(void) {
    RxGCTevAlphaPass pass;

    pass.field_0x24 = 0;
    pass.field_0x1C = 0;
    pass.mode = 4;
    pass.field_0x20 = 0;
    _rxGCTevAlphaPassSetup(&pass);
    apply_single_texture();
}

void reset_tev_stages(void) {
    RxGCTevAlphaPass pass;

    pass.field_0x24 = 0;
    pass.field_0x1C = 0;
    pass.mode = 4;
    pass.field_0x20 = 0;
    _rxGCTevAlphaPassCleanup(&pass);
}

#pragma scheduling reset
