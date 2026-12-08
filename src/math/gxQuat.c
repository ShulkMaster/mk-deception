#include "math/gxQuat.h"
#include "math/gxMat.h"
#include "math/gxMath.h"

static inline void gxQuatSlerpWeights(float abs_dot, float* first, float* second)
{
    float theta = gxMathArcCos(abs_dot);
    float inv_sin = 1.0f / gxMathSin(theta);

    *first = inv_sin * gxMathSin(*first * theta);
    *second = inv_sin * gxMathSin(*second * theta);
}

void gxQuatInterpQuat(Quat* out, Quat* q1, const Quat* q2, float t) {
    float absDot;
    float oneMinusT;
    float dot;
    float sign;
    Quat scaled;

    if (t < 0.0f) {
        t = 0.0f;
    }
    if (t > 1.0f) {
        t = 1.0f;
    }
    oneMinusT = 1.0f - t;
    dot = q1->w * q2->w + (q1->z * q2->z + (q1->x * q2->x + q1->y * q2->y));
    sign = 1.0f;
    absDot = dot;
    if (dot < 0.0f) {
        absDot = -dot;
        sign = -1.0f;
    }
    if (absDot < 0.999f) {
        gxQuatSlerpWeights(absDot, &t, &oneMinusT);
    }
    oneMinusT *= sign;
    scaled.x = q2->x * oneMinusT;
    scaled.y = q2->y * oneMinusT;
    scaled.z = q2->z * oneMinusT;
    scaled.w = q2->w * oneMinusT;
    out->x = t * q1->x + scaled.x;
    out->y = t * q1->y + scaled.y;
    out->z = t * q1->z + scaled.z;
    out->w = t * q1->w + scaled.w;
    if (absDot > 1.001f) {
        PSQUATNormalize(out, out);
    }
}

void gxVectV3V3ToQuat(Quat* out, const Vec* v1, const Vec* v2) {
    Vec axis __attribute__((aligned(16)));
    float dot;
    float scale;
    float wScale;

    dot = PSVECDotProduct(v1, v2);
    if (dot > 0.9999f) {
        out->x = 0.0f;
        out->y = 0.0f;
        out->z = 0.0f;
        out->w = 1.0f;
        return;
    }
    if (dot < -0.9999f) {
        float perpendicular_z = -v1->y;

        axis.y = v1->x;
        axis.x = 0.0f;
        axis.z = perpendicular_z;
        if (PSVECMag(&axis) < 0.001f) {
            axis.z = v1->x;
            axis.x = -v1->z;
            axis.y = 0.0f;
        }
        scale = gxMathFastInvSqrt(PSVECDotProduct(&axis, &axis));
        PSVECScale(&axis, &axis, scale);
        out->x = axis.x;
        out->y = axis.y;
        out->z = axis.z;
        out->w = 0.0f;
        return;
    }
    PSVECCrossProduct(v1, v2, &axis);
    scale = gxMathFastInvSqrt(PSVECDotProduct(&axis, &axis));
    wScale = gxMathFastSqrt(0.5f * (1.0f - dot));
    PSVECScale(&axis, &axis, scale * wScale);
    out->x = axis.x;
    out->y = axis.y;
    out->z = axis.z;
    out->w = gxMathFastSqrt(0.5f * (1.0f + dot));
}

void gxQuatQuatToMat(Mat33* out, const Quat* q) {
    Mtx m;

    PSMTXQuat(m, q);
    out->col0.x = m[0][0];
    out->col0.y = m[1][0];
    out->col0.z = m[2][0];
    out->flags_pad = 0.0f;
    out->col1.x = m[0][1];
    out->col1.y = m[1][1];
    out->col1.z = m[2][1];
    out->pad1 = 0.0f;
    out->col2.x = m[0][2];
    out->col2.y = m[1][2];
    out->col2.z = m[2][2];
    out->pad2 = 0.0f;
    out->flags = 3;
}

void gxQuatNorm(Quat* q) {
    PSQUATNormalize(q, q);
}

void gxQuatMul(Quat* out, const Quat* a, const Quat* b) {
    PSQUATMultiply(a, b, out);
}

void gxQuatCopy(Quat* dst, const Quat* src) {
    *dst = *src;
}

void gxQuatSetZero(Quat* q) {
    q->x = 0.0f;
    q->y = 0.0f;
    q->z = 0.0f;
    q->w = 1.0f;
}
