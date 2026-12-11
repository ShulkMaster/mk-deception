#ifndef RW_RWIM3D_H
#define RW_RWIM3D_H

#include "rw/rwplcore.h"

typedef struct RwMatrix RwMatrix;
typedef unsigned short RwImVertexIndex;

typedef struct RwIm3DVertex {
    RwV3d position;
    RwV3d normal;
    union {
        unsigned int color;
        struct {
            char red;
            char green;
            char blue;
            char alpha;
        } color_channels;
    };
    RwV2d texCoords;
} RwIm3DVertex;

typedef enum RwPrimitiveType {
    rwPRIMTYPELINELIST = 1,
    rwPRIMTYPEPOLYLINE = 2,
    rwPRIMTYPETRILIST = 3,
    rwPRIMTYPETRISTRIP = 4,
    rwPRIMTYPETRIFAN = 5,
    rwPRIMTYPEPOINTLIST = 6
} RwPrimitiveType;

RwIm3DVertex* RwIm3DTransform(RwIm3DVertex* vertices, unsigned int numVertices,
                              const RwMatrix* localToWorld, int flags);
int RwIm3DEnd(void);
int RwIm3DRenderIndexedPrimitive(RwPrimitiveType primitiveType,
                                    const RwImVertexIndex* indices,
                                    int numIndices);
int RwIm3DRenderPrimitive(RwPrimitiveType primitiveType);

#endif
