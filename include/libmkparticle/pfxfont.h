#ifndef LIBMKPARTICLE_PFXFONT_H
#define LIBMKPARTICLE_PFXFONT_H

#include "libmkparticle/color.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef void* (*PfxFontAllocFn)(unsigned int size);
typedef void (*PfxFontFreeFn)(void* ptr);

typedef struct RwTexture RwTexture;
typedef RwTexture FontFace;

typedef struct GlyphMetrics {
    float box_w;
    float box_h;
    float off_x;
    float off_y;
    float u0;
    float u1;
    float v0;
    float v1;
    float advance;
} GlyphMetrics;

typedef struct FontMetrics {
    char pad00[0x24];
    float cell_height;
    float letter_spacing;
    float line_height;
    float space_width;
    GlyphMetrics glyphs[1];
} FontMetrics;

static inline float font_metrics_get_cell_height(FontMetrics* metrics) {
    return metrics->cell_height;
}

typedef struct PfxFontSlot {
    FontFace* face;
    FontMetrics* metrics;
} PfxFontSlot;

typedef struct PfxFontTransform {
    float rx, ry, rz, field_0x0C;
    float ux, uy, uz, field_0x1C;
    float ax, ay, az, field_0x2C;
    float tx, ty, tz, field_0x3C;
} PfxFontTransform;

typedef struct PfxFontInstance {
    void* dl;
    unsigned int dl_size;
    unsigned int size;
    unsigned int pad0c;
    int locked;
    int color_override;
    union {
        unsigned int color;
#ifdef VERSION_GQNE5D
        PfxColor native_color;
#endif
        unsigned char rgba[4];
    };
    int char_count;
    void* verts;
    int verts_bytes;
    void* verts_raw;
    struct PfxFontInstance* next;
} PfxFontInstance;

typedef struct PfxFontString {
    PfxFontTransform* transform;
    char pad04[0x50];
    int height;
    int width;
    union {
        FontFace* face;
        RwTexture* texture;
    };
    PfxFontInstance instance0;
} PfxFontString;

void pfxfont_system_init(PfxFontAllocFn alloc_fn, PfxFontFreeFn free_fn);
void pfxfont_system_shutdown(void);
int pfxfont_get_width(FontMetrics* metrics, const char* text);
int pfxfont_get_height(FontMetrics* metrics, const char* text);
void pfxfont_set_string_color(PfxFontString* dest, unsigned int* color);
void pfxfont_string_init(PfxFontString* ctx);
void pfxfont_string_set(PfxFontString* ctx, PfxFontSlot* font, const char* text, float wrap_w,
                        int halign);
void pfxfont_set_transform(PfxFontString* ctx, const void* matrix44);
void pfxfont_string_render(PfxFontString* ctx, float x, float y);
void pfxfont_begin_render(void);
void pfxfont_end_render(void);
void pfxfont_string_cleanup(PfxFontString* ctx);

#ifdef __cplusplus
}
#endif

#endif
