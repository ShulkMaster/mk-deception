#ifndef RW_RPMATFX_H
#define RW_RPMATFX_H

#include "rw/rwcore_types.h"
#include "rw/rpmatfx_types.h"
#include "rw/rxpipeline.h"

int RpMatFXPluginAttach(void);
RpAtomic* RpMatFXAtomicEnableEffects(RpAtomic* atomic);
int RpMatFXAtomicQueryEffects(const RpAtomic* atomic);
RpWorldSector* RpMatFXWorldSectorEnableEffects(RpWorldSector* worldSector);
RpMaterial* RpMatFXMaterialSetEffects(RpMaterial* material,
                                      RpMatFXMaterialFlags effects);
RpMaterial* RpMatFXMaterialSetBumpMapTexture(RpMaterial*, RwTexture*);
RpMaterial* RpMatFXMaterialSetBumpMapFrame(RpMaterial*, RwFrame*);
RpMaterial* RpMatFXMaterialSetBumpMapCoefficient(RpMaterial*, float);
RwFrame* RpMatFXMaterialGetBumpMapFrame(const RpMaterial*);
float RpMatFXMaterialGetBumpMapCoefficient(const RpMaterial*);
RpMaterial* RpMatFXMaterialSetEnvMapTexture(RpMaterial*, RwTexture*);
RpMaterial* RpMatFXMaterialSetEnvMapFrame(RpMaterial*, RwFrame*);
RpMaterial* RpMatFXMaterialSetEnvMapFrameBufferAlpha(RpMaterial*, int);
RpMaterial* RpMatFXMaterialSetEnvMapCoefficient(RpMaterial*, float);
RwTexture* RpMatFXMaterialGetEnvMapTexture(const RpMaterial*);
RwFrame* RpMatFXMaterialGetEnvMapFrame(const RpMaterial*);
int RpMatFXMaterialGetEnvMapFrameBufferAlpha(const RpMaterial*);
float RpMatFXMaterialGetEnvMapCoefficient(const RpMaterial*);
RpMaterial* RpMatFXMaterialSetDualTexture(RpMaterial*, RwTexture*);
RpMaterial* RpMatFXMaterialSetDualBlendModes(RpMaterial*, RwBlendFunction,
                                             RwBlendFunction);
RwTexture* RpMatFXMaterialGetDualTexture(const RpMaterial*);
const RpMaterial* RpMatFXMaterialGetDualBlendModes(const RpMaterial*,
                                                   RwBlendFunction*,
                                                   RwBlendFunction*);
RpMaterial* RpMatFXMaterialSetUVTransformMatrices(RpMaterial*, RwMatrix*,
                                                  RwMatrix*);
const RpMaterial* RpMatFXMaterialGetUVTransformMatrices(const RpMaterial*,
                                                        RwMatrix**,
                                                        RwMatrix**);

#endif
