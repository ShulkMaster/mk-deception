#ifndef PLATFORM_GCINSTANCE_H
#define PLATFORM_GCINSTANCE_H

#include "rw/rpworld_types.h"

RWbastreamUnk02* inplaceSkinGeometryNativeRead(RWbastreamUnk02* stream, RpGeometry* geometry);
RpGeometry* inplaceGeometryNativeRead(RWbastreamUnk02* stream, RpGeometry* geometry);
int _inplaceNativeTextureRead(RWbastreamUnk02* stream, RwTexture** texture);

#endif
