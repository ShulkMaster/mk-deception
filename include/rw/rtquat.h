#ifndef RW_RTQUAT_H
#define RW_RTQUAT_H

#include "dolphin/types.h"
#include "math/gxQuat.h"
#include "rw/rwplcore.h"

typedef struct RwMatrixPosition {
    Vec value;
    unsigned int pad;
} RwMatrixPosition;
RETAIL_LAYOUT_CHECK(RwMatrixPositionSizeCheck,
    sizeof(RwMatrixPosition) == 0x10);

typedef struct RwMatrix {
    RwV3d right;
    unsigned int flags;
    RwV3d up;
    unsigned int pad1;
    RwV3d at;
    unsigned int pad2;
    union {
        struct {
            RwV3d pos;
            unsigned int pad3;
        };
        struct {
            Vec pos_vec;
            unsigned int pos_vec_pad;
        };
        RwMatrixPosition pos_row;
    };
} RwMatrix;
RETAIL_LAYOUT_CHECK(RwMatrixSizeCheck, sizeof(RwMatrix) == 0x40);

/* RenderWare's identity setter: rwMATRIXINTERNALIDENTITY | rwMATRIXTYPEORTHONORMAL. */
#define RwMatrixSetIdentityMacro(m)                                           \
    do {                                                                      \
        (m)->right.x = (m)->up.y = (m)->at.z = 1.0f;                          \
        (m)->right.y = (m)->right.z = (m)->up.x = 0.0f;                       \
        (m)->up.z = (m)->at.x = (m)->at.y = 0.0f;                             \
        (m)->pos.x = (m)->pos.y = (m)->pos.z = 0.0f;                          \
        (m)->flags = (m)->flags | 0x20003;                                    \
    } while (0)

typedef int RwOpCombineType;

float _rwSqrt(float num);

int RtQuatConvertFromMatrix(Quat* qpQuat, const RwMatrix* mpMatrix);

RwMatrix* RwMatrixTranslate(RwMatrix* matrix, const RwV3d* translation,
                            RwOpCombineType combineOp);
RwMatrix* RwMatrixScale(RwMatrix* matrix, const RwV3d* scale,
                        RwOpCombineType combineOp);
RwMatrix* RwMatrixRotate(RwMatrix* matrix, const RwV3d* axis, float angle,
                         RwOpCombineType combineOp);
RwMatrix* RwMatrixTransform(RwMatrix* matrix, const RwMatrix* transform,
                            RwOpCombineType combineOp);
RwMatrix* RwMatrixOrthoNormalize(RwMatrix* matrixOut,
                                 const RwMatrix* matrixIn);
void RwMatrixUpdate(RwMatrix* matrix);
RwMatrix* RwMatrixMultiply(RwMatrix* matrixOut, const RwMatrix* matrixIn1,
                           const RwMatrix* matrixIn2);
RwMatrix* RwMatrixInvert(RwMatrix* matrixOut, const RwMatrix* matrixIn);

#endif
