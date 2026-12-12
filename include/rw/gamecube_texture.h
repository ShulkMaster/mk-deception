#ifndef RW_GAMECUBE_TEXTURE_H
#define RW_GAMECUBE_TEXTURE_H

#include "dolphin/gx.h"
#include "rw/gamecube_globals.h"
#include "rw/rwcore_types.h"

typedef struct RwGameCubeRasterExt {
    GXTlutObj tlut;
    int format;
    int paletteFormat;
    unsigned int hasAlpha;
    void* allocation;
    void* imageData;
    void* paletteData;
    void* lockedTiledData;
    void* lockBuffer;
    GXTexRegion* textureRegion;
    unsigned short token;
    unsigned char maxLod;
    unsigned char lockedMipLevel;
} RwGameCubeRasterExt;

RETAIL_LAYOUT_CHECK(RwGameCubeRasterExtSizeCheck,
    sizeof(RwGameCubeRasterExt) == 0x34);

#define RW_RASTER_PLATFORM_DATA(raster) \
    ((RwGameCubeRasterExt*)((unsigned char*)(raster) + \
                           _RwGameCubeRasterExtOffset))

#endif
