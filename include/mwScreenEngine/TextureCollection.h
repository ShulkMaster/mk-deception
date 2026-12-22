#ifndef MWSCREENENGINE_TEXTURE_COLLECTION_H
#define MWSCREENENGINE_TEXTURE_COLLECTION_H

typedef struct RwTexture RwTexture;

typedef struct GVTexturePair {
    RwTexture** colors;
    RwTexture** alphas;
} GVTexturePair;

#ifdef VERSION_GQNE5D
typedef GVTexturePair GVTextureOut;
#define GV_TEXTURE_OUT_COLORS(out_) ((out_).colors)
#endif
#ifdef VERSION_SLUS_208_81
typedef RwTexture** GVTextureOut;
#define GV_TEXTURE_OUT_COLORS(out_) (out_)
#endif

typedef struct GVTextureCollection {
    unsigned char pad00[0x08];
    RwTexture** colors;
    RwTexture** alphas;
    unsigned char pad10[0x04];
    int count;
    unsigned int refreshFlag;
    unsigned int reloadFlag;
    unsigned char pad20[0x10];
} GVTextureCollection;

typedef struct GMTextureInfo_t {
    GVTextureCollection* data;
    int ready;
} GMTextureInfo_t;

#endif
