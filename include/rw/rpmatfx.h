#ifndef RW_RPMATFX_H
#define RW_RPMATFX_H

#include "rw/rwcore_types.h"
#include "rw/rpmatfx_types.h"
#include "rw/rxpipeline.h"

int RpMatFXPluginAttach(void);
RpAtomic* RpMatFXAtomicEnableEffects(RpAtomic* atomic);
int RpMatFXAtomicQueryEffects(RpAtomic* atomic);
RpMaterial* RpMatFXMaterialSetEffects(RpMaterial* material,
                                      RpMatFXMaterialFlags effects);
RpMaterial* RpMatFXMaterialSetDualTexture(RpMaterial*, RwTexture*);
RpMaterial* RpMatFXMaterialSetDualBlendModes(RpMaterial*, RwBlendFunction,
                                             RwBlendFunction);
RwTexture* RpMatFXMaterialGetDualTexture(RpMaterial*);
RpMaterial* RpMatFXMaterialGetDualBlendModes(RpMaterial*, RwBlendFunction*,
                                             RwBlendFunction*);
RpMaterial* RpMatFXMaterialSetUVTransformMatrices(RpMaterial*, RwMatrix*,
                                                  RwMatrix*);
RpMaterial* RpMatFXMaterialGetUVTransformMatrices(RpMaterial*, RwMatrix**,
                                                  RwMatrix**);

#endif
