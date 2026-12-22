#ifndef LIBMKPARTICLE_PFXFONT_H
#define LIBMKPARTICLE_PFXFONT_H

#include "libmkparticle/color.h"
#include "libmkparticle/pfxmath.h"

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

typedef struct PfxFontSlot {
    FontFace* face;
    FontMetrics* metrics;
} PfxFontSlot;

typedef struct PfxFontInstance {
#ifndef VERSION_4D570019
    void* dl;
    unsigned int dl_size;
    unsigned int size;
    unsigned int pad0c;
    int locked;
#endif
#ifdef VERSION_4D570019
    int field_00;
    int quad_count;
    void* vertex_buffer;
    void* locked_verts;
    float shader_offset[4];
    float shader_color[4];
    float shader_matrix[2][4];
#endif
    int color_override;
    ScreenColor_t color;
    int char_count;
#ifndef VERSION_4D570019
    void* verts;
#endif
    int verts_bytes;
    void* verts_raw;
    struct PfxFontInstance* next;
} PfxFontInstance;

typedef struct PfxFontString {
    PfxMatrix* transform;
    char transform_storage[0x50];
    int height;
    int width;
    FontFace* face;
    PfxFontInstance instance0;
} PfxFontString;

void pfxfont_system_init(PfxFontAllocFn alloc_fn, PfxFontFreeFn free_fn);
void pfxfont_system_shutdown(void);
int pfxfont_get_width(FontMetrics* metrics, const char* text);
int pfxfont_get_height(FontMetrics* metrics, const char* text);
void pfxfont_set_string_color(PfxFontString* dest, PfxColor* color);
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
