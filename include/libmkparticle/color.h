#ifndef LIBMKPARTICLE_COLOR_H
#define LIBMKPARTICLE_COLOR_H

#include "dolphin/types.h"
#include "libmkparticle/pfxmath.h"

typedef struct ScreenColor_t {
    unsigned char r;
    unsigned char g;
    unsigned char b;
    unsigned char a;
} ScreenColor_t;

RETAIL_LAYOUT_CHECK(ScreenColorSizeCheck, (sizeof(ScreenColor_t) == 0x04));

#ifdef VERSION_GQNE5D
typedef ScreenColor_t PfxColor;
#endif
#ifdef VERSION_4D570019
typedef ScreenColor_t PfxColor;
#endif
#if defined(VERSION_SLUS_208_81) && !defined(VERSION_4D570019)
typedef struct PfxColor {
    int r;
    int g;
    int b;
    int a;
} PFX_VECTOR_ALIGN PfxColor;

RETAIL_LAYOUT_CHECK(PfxColorSizeCheck, (sizeof(PfxColor) == 0x10));
#endif

void pfx_native_set_rgba(PfxColor* color, float r, float g, float b, float a);
void pfx_native_get_rgba(const PfxColor* color, float* r, float* g, float* b,
                         float* a);

#endif
