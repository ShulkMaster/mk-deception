#ifndef GAME_GCSPECSKIN_H
#define GAME_GCSPECSKIN_H

#include "gameware/p2core.h"
#include "rw/rtquat.h"

typedef struct RpMaterial RpMaterial;
typedef struct RwTexture RwTexture;
typedef struct RpAtomic RpAtomic;

struct SpecularGeometryPluginData {
    void* field_00;
    int material_index;
};

struct SpecMatrixPalette {
    RwMatrix matrix[30];
    unsigned int valid_bits;
};

#define MK_SPECULAR_GEOMETRY_PLUGIN(geometry)                            \
    ((struct SpecularGeometryPluginData*)((unsigned char*)(geometry) +   \
                                          SpecularGeometryOffset))

extern RWp2coreUnk01* SpecSkinAtomicPipeline;
extern RWp2coreUnk01* SpecSkinMaterialPipeline;
extern RwMatrix SpecularMatrix;

int SpecularCreatePipelines(void);
void SetupAtomicSpecularity(RpAtomic* atomic);
void CleanupSpecularity(RpMaterial* material, RwTexture* base_texture,
                        RwTexture* alpha_texture);
void ProcessSpecularity(RpMaterial* material, RwTexture* base_texture,
                        RwTexture* alpha_texture, int has_specular_map);

#endif
