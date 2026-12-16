#ifndef RW_GCSPECULAR_H
#define RW_GCSPECULAR_H

#include "rw/rpworld_types.h"

typedef union SpecularMaterialFlags {
    unsigned int word;
    struct {
        int hidden : 1;
        int reflectionPass : 1;
        int cullFront : 1;
        int swapMode : 1;
    } bits;
    struct {
        unsigned char value;
        unsigned char field_0x01[3];
    } raw;
    /* GQNE5D skin rendering reads these two signed one-bit fields. */
    struct {
        int hidden : 1;
        int reserved_1_3 : 3;
        int deferred : 1;
    } skinRender;
} SpecularMaterialFlags;

typedef struct SpecularMaterialPluginData {
    void* light;
    RwFrame* frame;
    RwTexture* texture;
    RwTexture* saved_texture;
    RpSurfaceProperties savedSurface;
    int clipValue;
    float shininess;
    RwRGBA tint;
    float gloss;
    SpecularMaterialFlags flags;
} SpecularMaterialPluginData;

int RpSpecularPluginAttach(void);

extern int SpecularMaterialOffset;
extern int SpecularGeometryOffset;
extern RwTexture* PhongTextures[3];
extern float PhongCoefficients[3];

#endif
