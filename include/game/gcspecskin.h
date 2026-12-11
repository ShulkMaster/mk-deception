#ifndef GAME_GCSPECSKIN_H
#define GAME_GCSPECSKIN_H

#include "gameware/p2core.h"

typedef struct RwMatrix RwMatrix;
typedef struct RpMaterial RpMaterial;
typedef struct RwTexture RwTexture;
typedef struct RpAtomic RpAtomic;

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
