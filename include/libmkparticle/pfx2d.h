#ifndef LIBMKPARTICLE_PFX2D_H
#define LIBMKPARTICLE_PFX2D_H

#ifdef __cplusplus
extern "C" {
#endif

typedef struct RwTexture RwTexture;

typedef struct Pfx2dVert {
    float x;
    float y;
    float u;
    float v;
#ifdef VERSION_GQNE5D
    unsigned char r;
    unsigned char g;
    unsigned char b;
    unsigned char a;
#endif
#ifdef VERSION_4D570019
    unsigned char r;
    unsigned char g;
    unsigned char b;
    unsigned char a;
#endif
#if defined(VERSION_SLUS_208_81) && !defined(VERSION_4D570019)
    int r;
    int g;
    int b;
    int a;
#endif
} Pfx2dVert;

typedef struct Pfx2dGpuVtx {
    union {
        unsigned int color;
        unsigned char rgba[4];
    };
    float u;
    float v;
    short x;
    short y;
} Pfx2dGpuVtx;

typedef struct Pfx2dObj {
    Pfx2dVert verts[4];
    int mirror;
    int tex_w;
    int tex_h;
    int x;
    int y;
    float scale_x;
    float scale_y;
    int src_blend;
    int dst_blend;
    Pfx2dGpuVtx gpu[4];
    RwTexture* alpha_texture;
    char padB8[0x10];
    RwTexture* texture;
    int pool_index;
} Pfx2dObj;

#define PFX2D_POOL_SIZE 0x1F4

void pfx2d_init(void);
Pfx2dObj* pfx2d_alloc_obj(void);
void pfx2d_free_obj(Pfx2dObj* obj);
void pfx2d_build_default_geometry(Pfx2dObj* obj);
void pfx2d_begin_render(void);
void pfx2d_end_render(void);
void pfx2d_render(Pfx2dObj* obj);

#ifdef __cplusplus
}
#endif

#endif
