#ifndef RW_ALPHAPASS_H
#define RW_ALPHAPASS_H

#include "rw/rwcore_types.h"
#include "rw/rpworld_types.h"

RwTexture* RpMaterialGetAlphaPassTexture(RpMaterial* material);
RwTexture* RpMaterialSetAlphaPassTexture(RpMaterial* material,
                                         RwTexture* texture);

#endif
