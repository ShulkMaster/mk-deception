#include "sofdec/sfx.h"

typedef struct CFTYcc420Planar {
    const u8* y;
    const u8* cb;
    const u8* cr;
    s32 y_stride;
    s32 cb_stride;
    s32 cr_stride;
    s32 reserved_18[4];
} CFTYcc420Planar;

RETAIL_LAYOUT_CHECK(CFTYcc420PlanarSizeCheck, sizeof(CFTYcc420Planar) == 0x28);

extern void CFT_Ycc420plnToY84C44(const CFTYcc420Planar* src, u8* dst_y, u8* dst_c, s32 dst_y_stride, s32 height);

static void sfxcnv_CnvOpeqYcc420plnToY84C44(SFXHandle* handle,
                                            SFXFrameInfo* frame, void* y,
                                            void* c)
{
    CFTYcc420Planar source;
    s32 pitch;
    s32 height;

    source.y = frame->y.pixels;
    source.cb = frame->cb.pixels;
    source.cr = frame->cr.pixels;
    source.y_stride = frame->y.width;
    source.cb_stride = frame->cb.width;
    source.cr_stride = frame->cr.width;

    pitch = handle->output_width == 0 ? frame->y.width : handle->output_width;
    height = handle->output_height;
    if (height == 0) {
        height = frame->y.height;
    }
    if (sfxcnv_IsCnvUpHalf(handle) == 1) {
        height /= 2;
    }
    CFT_Ycc420plnToY84C44(&source, y, c, pitch, height);
}

void SFX_CnvFrmYcc420plnToY84C44(SFXHandle* handle,
                                  SFXFrameInfo* frame,
                                  void* y, void* c)
{
    switch (handle->composition_mode) {
    case 0x11:
    case 0x101:
        sfxcnv_CnvOpeqYcc420plnToY84C44(handle, frame, y, c);
        break;
    case 0x21:
    case 0x31:
    case 0x41:
    case 0x51:
    case 0x61:
    case 0x71:
    case 0xF1:
    case 0x111:
    case 0x1001:
    default:
        SFXLIB_Error(handle, frame,
                     "E201192: CnvToY84C44 : compo is not support.");
        break;
    }
}
