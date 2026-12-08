#ifndef GX_MAT_H
#define GX_MAT_H

#include "math/gxVect.h"

typedef struct Mat33 {
    Vec col0;
    union {
        int flags;
        float flags_pad;
    };
    Vec col1;
    float pad1;
    Vec col2;
    float pad2;
} Mat33;

#ifdef __cplusplus
extern "C" {
#endif

void gxMat33Tx31(Vec* out, Vec* v, Mat33* m);
void gxMatScaledByV3(Mat33* out, Mat33* in, Vec* scale);
void gxMat33x33_Check(Mat33* out, const Mat33* a, const Mat33* b);
void gxMatV3MatAddV3_Check(Vec* out, Vec* v, Mat33* m, Vec* add);
void gxMatV3MatAddV3(Vec* out, Vec* v, Mat33* m, Vec* add);
void gxMat33x33(Mat33* out, const Mat33* a, const Mat33* b);

#ifdef __cplusplus
}
#endif

#endif
