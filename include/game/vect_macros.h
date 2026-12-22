#ifndef MKD_GAME_VECT_MACROS_H
#define MKD_GAME_VECT_MACROS_H

#include "math/gxMath.h"
#include "math/gxVect.h"

#define GX_VECT_COPY(out, in) \
    do { \
        (out)->x = (in)->x; \
        (out)->y = (in)->y; \
        (out)->z = (in)->z; \
    } while (0)

#define GX_VECT_ADD(out, a, b) \
    do { \
        (out)->x = (a)->x + (b)->x; \
        (out)->y = (a)->y + (b)->y; \
        (out)->z = (a)->z + (b)->z; \
    } while (0)

#define GX_VECT_SUB(out, a, b) \
    do { \
        (out)->x = (a)->x - (b)->x; \
        (out)->y = (a)->y - (b)->y; \
        (out)->z = (a)->z - (b)->z; \
    } while (0)

#define GX_VECT_ADD_XZ(out, a, b) \
    do { \
        (out)->x = (a)->x + (b)->x; \
        (out)->z = (a)->z + (b)->z; \
    } while (0)

#define GX_VECT_SUB_XZ(out, a, b) \
    do { \
        (out)->x = (a)->x - (b)->x; \
        (out)->z = (a)->z - (b)->z; \
    } while (0)

#define GX_VECT_SCALE(out, in, scale) \
    do { \
        (out)->x = (in)->x * (scale); \
        (out)->y = (in)->y * (scale); \
        (out)->z = (in)->z * (scale); \
    } while (0)

#define GX_VECT_NORMALIZE_TO(out, in) \
    do { \
        float inverse_length_; \
        float length_squared_; \
        length_squared_ = (in)->x * (in)->x + (in)->y * (in)->y + (in)->z * (in)->z; \
        inverse_length_ = gxMathFastInvSqrt(length_squared_); \
        GX_VECT_SCALE(out, in, inverse_length_); \
    } while (0)

#define GX_VECT_NORMALIZE(vector) \
    do { \
        GX_VECT_NORMALIZE_TO(vector, vector); \
    } while (0)

#define GX_VECT_SCALE_XZ(out, in, scale) \
    do { \
        (out)->x = (in)->x * (scale); \
        (out)->z = (in)->z * (scale); \
    } while (0)

#define GX_VECT_NORMALIZE_XZ_TO(out, in) \
    do { \
        float inverse_length_; \
        float length_squared_; \
        length_squared_ = (in)->x * (in)->x + (in)->z * (in)->z; \
        inverse_length_ = gxMathFastInvSqrt(length_squared_); \
        GX_VECT_SCALE_XZ(out, in, inverse_length_); \
    } while (0)

#define GX_VECT_NORMALIZE_XZ(vector) \
    do { \
        GX_VECT_NORMALIZE_XZ_TO(vector, vector); \
    } while (0)

#endif
