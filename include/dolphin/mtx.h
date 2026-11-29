#ifndef DOLPHIN_MTX_H
#define DOLPHIN_MTX_H

#include "dolphin/types.h"

typedef float Mtx[3][4];
typedef float Mtx44[4][4];
typedef float (*MtxPtr)[4];
RETAIL_LAYOUT_CHECK(MtxSizeCheck, sizeof(Mtx) == 0x30);
RETAIL_LAYOUT_CHECK(Mtx44SizeCheck, sizeof(Mtx44) == 0x40);

#include "math/gxVect.h"

typedef Vec Point3d;
typedef struct Quat Quat;

#ifdef __cplusplus
extern "C" {
#endif

void C_MTXFrustum(Mtx44 matrix, float top, float bottom, float left,
                  float right, float near_plane, float far_plane);
void C_MTXOrtho(Mtx44 matrix, float top, float bottom, float left,
                float right, float near_plane, float far_plane);
void C_MTXLookAt(Mtx matrix, const Point3d* camera_position,
                 const Vec* camera_up, const Point3d* target);
void PSMTXIdentity(Mtx matrix);
void PSMTXTrans(Mtx matrix, float x, float y, float z);
void PSMTXScale(Mtx matrix, float x, float y, float z);
void PSMTXConcat(const Mtx a, const Mtx b, Mtx output);
void PSMTXQuat(Mtx matrix, const Quat* quaternion);
void PSMTXMultVec(const Mtx matrix, const Vec* source, Vec* destination);

#ifdef __cplusplus
}
#endif

#endif
