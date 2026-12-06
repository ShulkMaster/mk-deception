#ifndef RW_RWVECTOR_H
#define RW_RWVECTOR_H

#include "rw/rtquat.h"
#include "rw/rwplcore.h"

RwV3d* RwV3dTransformPoints(RwV3d* pointsOut, const RwV3d* pointsIn,
                            int numPoints, const RwMatrix* matrix);
RwV3d* RwV3dTransformVector(RwV3d* vectorOut, const RwV3d* vectorIn,
                            const RwMatrix* matrix);

#endif
