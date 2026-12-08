#ifndef LIBMKPARTICLE_PFX_RW_TYPES_H
#define LIBMKPARTICLE_PFX_RW_TYPES_H

typedef struct PfxNativeRasterView PfxNativeRasterView;
typedef struct RwTexture RwTexture;

typedef struct PfxRwTextureView {
    PfxNativeRasterView* raster;
} PfxRwTextureView;

static inline PfxRwTextureView* pfx_rw_texture_view(RwTexture* texture) {
    return (PfxRwTextureView*)texture;
}

#endif
