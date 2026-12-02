#ifndef LIBMKPARTICLE_COLOR_H
#define LIBMKPARTICLE_COLOR_H

#include "dolphin/types.h"
#include "libmkparticle/pfxmath.h"

/**
 * Native particle color stored as four channels.
 *
 * The type/member names are descriptive; retail code proves the offsets and
 * load widths.
 */
typedef struct PfxColor {
#ifdef VERSION_GQNE5D
    unsigned char r; /**< Retail offset 0x00: red channel. */
    unsigned char g; /**< Retail offset 0x01: green channel. */
    unsigned char b; /**< Retail offset 0x02: blue channel. */
    unsigned char a; /**< Retail offset 0x03: alpha channel. */
#endif
#ifdef VERSION_SLUS_208_81
    int r;
    int g;
    int b;
    int a;
#endif
} PFX_VECTOR_ALIGN PfxColor;

#ifdef VERSION_GQNE5D
RETAIL_LAYOUT_CHECK(PfxColorSizeCheck, (sizeof(PfxColor) == 0x04));
#endif
#ifdef VERSION_SLUS_208_81
RETAIL_LAYOUT_CHECK(PfxColorSizeCheck, (sizeof(PfxColor) == 0x10));
#endif

void pfx_native_set_rgba(PfxColor* color, float r, float g, float b, float a);
void pfx_native_get_rgba(const PfxColor* color, float* r, float* g, float* b,
                         float* a);

#endif
