#include "math/mk_math.h"
#include "math/gxMath.h"
#include "runtime/cmath.h"

Vec Xaxis = {1.0f, 0.0f, 0.0f};
Vec Yaxis = {0.0f, 1.0f, 0.0f};
Vec Zaxis = {0.0f, 0.0f, 1.0f};
Quat identity_quat = {0.0f, 0.0f, 0.0f, 1.0f};
MKMATRIX tmp_matrix;

static const float Q_EPSILON = 0.001f;

MKMATRIX* MKMatrixRotate(MKMATRIX* m, const Vec* axis, float angle, int combine) {
    return RwMatrixRotate(m, (const RwV3d*)axis, angle, combine);
}

MKMATRIX* MKMatrixScale(MKMATRIX* m, const Vec* scale, int combine) {
    return RwMatrixScale(m, (const RwV3d*)scale, combine);
}

MKMATRIX* MKMatrixTranslate(MKMATRIX* m, const Vec* delta, int combine) {
    return RwMatrixTranslate(m, (const RwV3d*)delta, combine);
}

void MKMatrixSetIdentity(MKMATRIX* m) {
    m->at.z = 1.0f;
    m->up.y = 1.0f;
    m->right.x = 1.0f;
    m->up.x = 0.0f;
    m->right.z = 0.0f;
    m->right.y = 0.0f;
    m->at.y = 0.0f;
    m->at.x = 0.0f;
    m->up.z = 0.0f;
    m->pos.z = 0.0f;
    m->pos.y = 0.0f;
    m->pos.x = 0.0f;
    m->flags |= 0x20003U;
}

MKMATRIX* MKMatrixRotatXZYScaleTranslate(MKMATRIX* m, float angX, float angZ, float angY,
                                         const Vec* scale, const Vec* translate) {
    Vec xax = {1.0f, 0.0f, 0.0f};
    Vec yax = {0.0f, 1.0f, 0.0f};
    Vec zax = {0.0f, 0.0f, 1.0f};
    MKMatrixRotate(m, &xax, angX, 0);
    MKMatrixRotate(m, &zax, angZ, 1);
    MKMatrixRotate(m, &yax, angY, 1);
    MKMatrixScale(m, scale, 1);
    MKMatrixTranslate(m, translate, 2);
    return m;
}

MKMATRIX* MKMatrixRotateScaleTranslate(MKMATRIX* m, const Vec* axis, float angle, const Vec* scale,
                                       const Vec* translate) {
    MKMatrixRotate(m, axis, angle, 0);
    MKMatrixScale(m, scale, 2);
    MKMatrixTranslate(m, translate, 2);
    return m;
}

void y_angle_to_MKMATRIX(float angle_y, MKMATRIX* m) {
    float c;
    float s;
    gxMathCosSin(&c, &s, angle_y);
    m->right.x = c;
    m->right.y = 0.0f;
    m->right.z = -s;
    m->up.x = 0.0f;
    m->up.y = 1.0f;
    m->up.z = 0.0f;
    m->at.x = s;
    m->at.y = 0.0f;
    m->at.z = c;
    m->flags = 3;
}

void YXZ_angles_to_MKMATRIX(const Vec* angles, MKMATRIX* m) {
    float cz;
    float sz;
    float cx;
    float sx;
    float cy;
    float sy;
    float cycz;
    float cysz;
    float czsy;
    float sysz;

    gxMathCosSin(&cx, &sx, angles->x);
    gxMathCosSin(&cy, &sy, angles->y);
    gxMathCosSin(&cz, &sz, angles->z);

    cycz = cy * cz;
    cysz = cy * sz;
    czsy = cz * sy;
    sysz = sy * sz;
    m->right.x = sx * sysz + cycz;
    m->right.y = cx * sz;
    m->right.z = cysz * sx - czsy;
    m->up.x = sx * czsy - cysz;
    m->up.y = cx * cz;
    m->up.z = sx * cycz + sysz;
    m->at.x = sy * cx;
    m->at.y = -sx;
    m->at.z = cy * cx;
    m->flags = 3;
}

void ZYX_angles_to_MKMATRIX(const Vec* angles, MKMATRIX* m) {
    Vec saved;
    Vec neg;
    float angle_y;
    float angle_x;

    saved = *(Vec*)&m->pos;
    neg.x = -1.0f * saved.x;
    neg.y = -1.0f * saved.y;
    neg.z = -1.0f * saved.z;
    MKMatrixTranslate(m, &neg, 2);
    MKMatrixRotate(m, &Zaxis, 57.29578f * angles->z, 0);
    angle_y = angles->y;
    if (angle_y) {
        MKMatrixRotate(m, &Yaxis, 57.29578f * angle_y, 1);
    }
    angle_x = angles->x;
    if (angle_x) {
        MKMatrixRotate(m, &Xaxis, 57.29578f * angle_x, 1);
    }
    MKMatrixTranslate(m, &saved, 2);
}

void XYZ_angles_to_MKMATRIX(const Vec* angles, MKMATRIX* m) {
    Vec saved;
    Vec neg;
    float y_angle;
    float z_angle;

    saved = *(Vec*)&m->pos;
    neg.x = -1.0f * saved.x;
    neg.y = -1.0f * saved.y;
    neg.z = -1.0f * saved.z;
    MKMatrixTranslate(m, &neg, 2);
    MKMatrixRotate(m, &Xaxis, 57.29578f * angles->x, 0);
    y_angle = angles->y;
    if (y_angle) {
        MKMatrixRotate(m, &Yaxis, 57.29578f * y_angle, 1);
    }
    z_angle = angles->z;
    if (z_angle) {
        MKMatrixRotate(m, &Zaxis, 57.29578f * z_angle, 1);
    }
    MKMatrixTranslate(m, &saved, 2);
}

void mat_to_quat(Quat* out, const MKMATRIX* m) {
    RtQuatConvertFromMatrix(out, m);
}

void YXZ_angles_to_quat(const Vec* angles, Quat* out) {
    MKMATRIX m;

    YXZ_angles_to_MKMATRIX(angles, &m);
    RtQuatConvertFromMatrix(out, &m);
}

void quat_to_mat(MKMATRIX* out, const Quat* q) {
    float xx;
    float yy;
    float zz;
    float yz;
    float zx;
    float xy;
    float wx;
    float wy;
    float wz;
    float x;
    float y;
    float z;
    float w;

    x = q->x;
    y = q->y;
    z = q->z;
    w = q->w;
    xx = x * x;
    yy = y * y;
    zz = z * z;
    yz = y * z;
    zx = z * x;
    xy = x * y;
    wx = w * x;
    wy = w * y;
    wz = w * z;

    out->right.x = 1.0f - 2.0f * (yy + zz);
    out->right.y = 2.0f * (xy + wz);
    out->right.z = 2.0f * (zx - wy);
    out->up.x = 2.0f * (xy - wz);
    out->up.y = 1.0f - 2.0f * (xx + zz);
    out->up.z = 2.0f * (yz + wx);
    out->at.x = 2.0f * (zx + wy);
    out->at.y = 2.0f * (yz - wx);
    out->at.z = 1.0f - 2.0f * (xx + yy);
    out->flags = 3;
}

void v3_v3_to_quat(Quat* out, Vec* v1, Vec* v2) {
    float dot = v1->x * v2->x + v1->y * v2->y + v1->z * v2->z;
    float ax;
    float ay;
    float az;
    float len;
    float inv;
    float w;

    if (dot > 0.9999f) {
        out->x = 0.0f;
        out->y = 0.0f;
        out->z = 0.0f;
        out->w = 1.0f;
        return;
    }
    if (dot < -0.9999f) {
        ax = 0.0f;
        ay = v1->x;
        az = -v1->y;
        len = gxMathFastSqrt(ay * ay + az * az);
        if (len < 0.001f) {
            ax = -v1->z;
            ay = 0.0f;
            az = v1->x;
        }
        inv = gxMathFastInvSqrt(ax * ax + ay * ay + az * az);
        ax *= inv;
        ay *= inv;
        az *= inv;
        out->x = ax;
        out->y = ay;
        out->z = az;
        out->w = 0.0f;
        return;
    }
    ax = v1->y * v2->z - v1->z * v2->y;
    ay = v1->z * v2->x - v1->x * v2->z;
    az = v1->x * v2->y - v1->y * v2->x;
    inv = gxMathFastInvSqrt(ax * ax + ay * ay + az * az);
    ax *= inv;
    ay *= inv;
    az *= inv;
    w = gxMathFastSqrt(0.5f * (1.0f - dot));
    ax *= w;
    ay *= w;
    az *= w;
    out->x = ax;
    out->y = ay;
    out->z = az;
    out->w = gxMathFastSqrt(0.5f * (1.0f + dot));
}

static void normalize_quat(Quat* q) {
    float len = q->x * q->x + q->y * q->y + q->z * q->z + q->w * q->w;

    if (len < 1.0f - Q_EPSILON || len > 1.0f + Q_EPSILON) {
        len = gxMathFastInvSqrt(len);
        q->x *= len;
        q->y *= len;
        q->z *= len;
        q->w *= len;
    }
}

void quat_x_quat(Quat* out, const Quat* a, const Quat* b) {
    float ax = a->x;
    float ay = a->y;
    float az = a->z;
    float aw = a->w;
    float bx = b->x;
    float by = b->y;
    float bz = b->z;
    float bw = b->w;
    float x = ax * bw;
    float y = ay * bw;
    float z = az * bw;
    out->x = x + aw * bx + ay * bz - az * by;
    out->y = y + aw * by + az * bx - ax * bz;
    out->z = z + aw * bz + ax * by - ay * bx;
    out->w = aw * bw - ax * bx - ay * by - az * bz;
}

void interp_quat(Quat* out, Quat* q1, Quat* q2, float t) {
    float oneMinusT;
    float dot;
    float theta;
    float invSin;
    float sign;

    if (t < 0.0f) {
        t = 0.0f;
    }
    if (t > 1.0f) {
        t = 1.0f;
    }
    oneMinusT = 1.0f - t;
    sign = 1.0f;
    dot = q1->x * q2->x + q1->y * q2->y + q1->z * q2->z + q1->w * q2->w;
    if (dot < 0.0f) {
        dot = -dot;
        sign = -1.0f;
    }
    if (dot < 1.0f - Q_EPSILON) {
        theta = gxMathArcCos(dot);
        invSin = 1.0f / gxMathSin(theta);
        t = invSin * gxMathSin(t * theta);
        oneMinusT = invSin * gxMathSin(oneMinusT * theta);
    }
    oneMinusT *= sign;
    out->x = t * q1->x + oneMinusT * q2->x;
    out->y = t * q1->y + oneMinusT * q2->y;
    out->z = t * q1->z + oneMinusT * q2->z;
    out->w = t * q1->w + oneMinusT * q2->w;
    if (dot > 1.0f + Q_EPSILON) {
        normalize_quat(out);
    }
}

float quat_extract_ang_y(Quat* q) {
    MKMATRIX m;
    float ang;

    quat_to_mat(&m, q);
    if (m.at.z >= 0.0f) {
        if (m.at.z < 0.00001f) {
            ang = -1.5707964f;
        } else {
            ang = gxMathArcTan(m.at.x / m.at.z);
            if (ang < 0.0f) {
                ang = 6.2831855f + ang;
            }
        }
    } else {
        if (-m.at.z < 0.00001f) {
            ang = 1.5707964f;
        } else {
            ang = 3.1415927f + gxMathArcTan(m.at.x / m.at.z);
        }
    }
    return ang;
}

float ang_sub_ang(float a, float b) {
    float d = a - b;
    if (d > 3.1415927f) {
        d -= 6.2831855f;
        return d;
    }
    if (d < -3.1415927f) {
        d += 6.2831855f;
        return d;
    }
    return d;
}

void set_mat(MKMATRIX* dst, const MKMATRIX* src) {
    *dst = *src;
}

void mat_x_mat(MKMATRIX* out, MKMATRIX* a, MKMATRIX* b) {
    out->right.x = a->right.x * b->right.x + a->right.y * b->up.x + a->right.z * b->at.x;
    out->right.y = a->right.x * b->right.y + a->right.y * b->up.y + a->right.z * b->at.y;
    out->right.z = a->right.x * b->right.z + a->right.y * b->up.z + a->right.z * b->at.z;
    out->up.x = a->up.x * b->right.x + a->up.y * b->up.x + a->up.z * b->at.x;
    out->up.y = a->up.x * b->right.y + a->up.y * b->up.y + a->up.z * b->at.y;
    out->up.z = a->up.x * b->right.z + a->up.y * b->up.z + a->up.z * b->at.z;
    out->at.x = a->at.x * b->right.x + a->at.y * b->up.x + a->at.z * b->at.x;
    out->at.y = a->at.x * b->right.y + a->at.y * b->up.y + a->at.z * b->at.y;
    out->at.z = a->at.x * b->right.z + a->at.y * b->up.z + a->at.z * b->at.z;
    out->flags = a->flags & b->flags;
}

void p3_x_mat(Vec* out, Vec* p, MKMATRIX* m) {
    out->x = m->pos.x + (p->z * m->at.x + (p->x * m->right.x + p->y * m->up.x));
    out->y = m->pos.y + (p->z * m->at.y + (p->x * m->right.y + p->y * m->up.y));
    out->z = m->pos.z + (p->z * m->at.z + (p->x * m->right.z + p->y * m->up.z));
}

void v3_x_mat(Vec* out, Vec* v, MKMATRIX* m) {
    out->x = v->x * m->right.x + v->y * m->up.x + v->z * m->at.x;
    out->y = v->x * m->right.y + v->y * m->up.y + v->z * m->at.y;
    out->z = v->x * m->right.z + v->y * m->up.z + v->z * m->at.z;
}

void v3_x_mat_add_v3(Vec* out, Vec* v, MKMATRIX* m, Vec* add) {
    out->x = add->x + (v->x * m->right.x + v->y * m->up.x + v->z * m->at.x);
    out->y = add->y + (v->x * m->right.y + v->y * m->up.y + v->z * m->at.y);
    out->z = add->z + (v->x * m->right.z + v->y * m->up.z + v->z * m->at.z);
}

void v3_x_mat_sub_v3(Vec* out, Vec* v, MKMATRIX* m, Vec* sub) {
    out->x = (v->x * m->right.x + v->y * m->up.x + v->z * m->at.x) - sub->x;
    out->y = (v->x * m->right.y + v->y * m->up.y + v->z * m->at.y) - sub->y;
    out->z = (v->x * m->right.z + v->y * m->up.z + v->z * m->at.z) - sub->z;
}

void mat_scaled_by_v3(MKMATRIX* out, MKMATRIX* m, Vec* scale) {
    out->right.x = m->right.x * scale->x;
    out->right.y = m->right.y * scale->x;
    out->right.z = m->right.z * scale->x;
    out->up.x = m->up.x * scale->y;
    out->up.y = m->up.y * scale->y;
    out->up.z = m->up.z * scale->y;
    out->at.x = m->at.x * scale->z;
    out->at.y = m->at.y * scale->z;
    out->at.z = m->at.z * scale->z;
    out->flags &= ~1U;
}

void v3_to_xy_ang(Vec* ang, Vec* v) {
    float len;
    ang->z = 0.0f;
    ang->y = gxMathArcTanYX(v->x, v->z);
    len = gxMathFastSqrt(v->x * v->x + v->z * v->z);
    ang->x = -gxMathArcTanYX(v->y, len);
}

void v3_to_xy_ang_high_freq(Vec* ang, Vec* v) {
    float len;
    ang->z = 0.0f;
    len = gxMathFastSqrt(v->x * v->x + v->z * v->z);
    ang->y = atan2(v->x, v->z);
    ang->x = -(float)atan2(v->y, len);
}

void v3_to_xz_ang(Vec* ang, Vec* v) {
    float len;
    ang->z = gxMathArcTanYX(v->y, v->x);
    ang->y = 0.0f;
    len = gxMathFastSqrt(v->x * v->x + v->y * v->y);
    ang->x = gxMathArcTanYX(v->z, len);
}

float norm_angle(float ang) {
    return norm_angle_inline(ang);
}

void norm_angles_v3(Vec* ang) {
    ang->x = norm_angle_inline(ang->x);
    ang->y = norm_angle_inline(ang->y);
    ang->z = norm_angle_inline(ang->z);
}

static float fn_stub2(void) {
    return 3.1415927f;
}

void interp_v3(Vec* out, Vec* a, Vec* b, float t) {
    float s = 1.0f - t;

    out->x = a->x * t + b->x * s;
    out->y = a->y * t + b->y * s;
    out->z = a->z * t + b->z * s;
}

void scale_v3(Vec* out, Vec* v, float s) {
    out->x = v->x * s;
    out->y = v->y * s;
    out->z = v->z * s;
}

void v3_x_v_add_v3(Vec* dst, const Vec* v, float s) {
    dst->x = v->x * s + dst->x;
    dst->y = v->y * s + dst->y;
    dst->z = v->z * s + dst->z;
}

void v3_add_v3(Vec* out, Vec* a, Vec* b) {
    out->x = a->x + b->x;
    out->y = a->y + b->y;
    out->z = a->z + b->z;
}

void v3_add_v3_scaled(Vec* out, Vec* a, Vec* b, float s) {
    out->x = b->x * s + a->x;
    out->y = b->y * s + a->y;
    out->z = b->z * s + a->z;
}

void v3_sub_v3(Vec* out, Vec* a, Vec* b) {
    out->x = a->x - b->x;
    out->y = a->y - b->y;
    out->z = a->z - b->z;
}

float v3_dot_v3(const Vec* a, const Vec* b) {
    return a->x * b->x + a->y * b->y + a->z * b->z;
}

void v3_cross_v3(Vec* out, Vec* a, Vec* b) {
    out->x = a->y * b->z - a->z * b->y;
    out->y = a->z * b->x - a->x * b->z;
    out->z = a->x * b->y - a->y * b->x;
}

float length_v3(Vec* v) {
    return gxMathFastSqrt(v->x * v->x + v->y * v->y + v->z * v->z);
}

void zero_v3(Vec* v) {
    v->z = 0.0f;
    v->y = 0.0f;
    v->x = 0.0f;
}

void normalize_v3(Vec* v) {
    float inv = gxMathFastInvSqrt(v->x * v->x + v->y * v->y + v->z * v->z);
    v->x = v->x * inv;
    v->y *= inv;
    v->z *= inv;
}

float normalize_v3_length(Vec* v) {
    float len = gxMathFastSqrt(v->x * v->x + v->y * v->y + v->z * v->z);
    float inv;
    if (len > 0.0f) {
        inv = 1.0f / len;
    } else {
        inv = len;
    }
    v->x *= inv;
    v->y *= inv;
    v->z *= inv;
    return len;
}

void v3_blend3(Vec* out, Vec* weights, Vec* a, Vec* b, Vec* c) {
    out->x = weights->z * c->x + (weights->x * a->x + weights->y * b->x);
    out->y = weights->z * c->y + (weights->x * a->y + weights->y * b->y);
    out->z = weights->z * c->z + (weights->x * a->z + weights->y * b->z);
}

void uv_v3_to_v3(Vec* out, Vec* from, Vec* to) {
    float inv;

    out->x = to->x - from->x;
    out->y = to->y - from->y;
    out->z = to->z - from->z;
    inv = gxMathFastInvSqrt(out->x * out->x + out->y * out->y + out->z * out->z);
    out->x = out->x * inv;
    out->y *= inv;
    out->z *= inv;
}

float uv_v3_to_v3_dist(Vec* out, Vec* from, Vec* to) {
    float len;
    float inv;

    out->x = to->x - from->x;
    out->y = to->y - from->y;
    out->z = to->z - from->z;
    len = gxMathFastSqrt(out->x * out->x + out->y * out->y + out->z * out->z);
    if (len > 0.0f) {
        inv = 1.0f / len;
    } else {
        inv = len;
    }
    out->x *= inv;
    out->y *= inv;
    out->z *= inv;
    return len;
}

void uv_from_angles_xy(Vec* out, float angX, float angY) {
    float cx;
    angX = -angX;
    out->y = gxMathSin(angX);
    cx = gxMathCos(angX);
    out->x = cx * gxMathSin(angY);
    out->z = cx * gxMathCos(angY);
}

void uv_from_angle_y(Vec* out, float angY) {
    out->x = gxMathSin(angY);
    out->y = 0.0f;
    out->z = gxMathCos(angY);
}

float dist_v3_to_v3(Vec* a, Vec* b) {
    return gxMathFastSqrt(dist2_v3_to_v3(a, b));
}

float dist2_v3_to_v3(const Vec* a, const Vec* b) {
    float dx = b->x - a->x;
    float dy = b->y - a->y;
    float dz = b->z - a->z;
    return dx * dx + dy * dy + dz * dz;
}

void midpoint_v3(Vec* out, Vec* a, Vec* b) {
    out->x = 0.5f * (a->x + b->x);
    out->y = 0.5f * (a->y + b->y);
    out->z = 0.5f * (a->z + b->z);
}

void scale_xz(Vec* out, Vec* v, float s) {
    out->x = v->x * s;
    out->z = v->z * s;
}

float xz_to_y_ang(Vec* v) {
    return gxMathArcTanYX(v->x, v->z);
}

void xz_unit_vector(Vec* out, Vec* from, Vec* to) {
    xz_unit_vector_recip(out, from, to);
}

float xz_unit_vector_recip(Vec* out, Vec* from, Vec* to) {
    float inv;

    out->y = 0.0f;
    out->x = to->x - from->x;
    out->z = to->z - from->z;
    inv = gxMathFastInvSqrt(out->x * out->x + out->z * out->z);
    out->x = out->x * inv;
    out->z *= inv;
    return inv;
}

float xz_dot_xz(const Vec* a, const Vec* b) {
    return a->x * b->x + a->z * b->z;
}

float length_xz(Vec* v) {
    return gxMathFastSqrt(v->x * v->x + v->z * v->z);
}

void normalize_xz(Vec* v) {
    float inv = gxMathFastInvSqrt(v->x * v->x + v->z * v->z);
    v->x = v->x * inv;
    v->z *= inv;
}

void xz_x_v_add_xz(Vec* dst, Vec* v, float s) {
    dst->x = v->x * s + dst->x;
    dst->z = v->z * s + dst->z;
}

void rotate_xz(Vec* out, const Vec* v, float ang)
{
    float x_component;
    float z = v->z;
    float x = v->x;
    x_component = x * gxMathCos(ang);
    out->x = z * gxMathSin(ang) + x_component;
    x_component = x * gxMathSin(ang);
    out->z = z * gxMathCos(ang) - x_component;
}

float dist_xz_to_xz(Vec* a, Vec* b) {
    return gxMathFastSqrt(dist2_xz_to_xz(a, b));
}

float dist2_xz_to_xz(const Vec* a, const Vec* b) {
    float dx = b->x - a->x;
    float dz = b->z - a->z;
    return dx * dx + dz * dz;
}

int ray_cyl_intersection(const Vec* origin, const Vec* dir, const Vec* cylPos, const Vec* cylAxis,
                         float radius, float* tNear, float* tFar) {
    Vec n;
    float lenN;
    Vec displacement;
    float invLen;
    float dist;
    int hit;
    Vec perpendicular;
    Vec vector;
    float lenQ;
    float invQ;
    float tMid;
    float halfChord;
    float denom;
    float chordOffset;
    float lenO;

    displacement.x = origin->x - cylPos->x;
    displacement.y = origin->y - cylPos->y;
    displacement.z = origin->z - cylPos->z;
    n.x = dir->y * cylAxis->z - dir->z * cylAxis->y;
    n.y = dir->z * cylAxis->x - dir->x * cylAxis->z;
    n.z = dir->x * cylAxis->y - dir->y * cylAxis->x;
    lenN = n.x * n.x + n.y * n.y + n.z * n.z;
    invLen = gxMathFastSqrt(lenN);

    if (invLen < 0.00001f) {
        dist = displacement.x * cylAxis->x + displacement.y * cylAxis->y + displacement.z * cylAxis->z;
        perpendicular.x = cylAxis->x * -dist;
        perpendicular.y = cylAxis->y * -dist;
        perpendicular.z = cylAxis->z * -dist;
        perpendicular.x += displacement.x;
        perpendicular.y += displacement.y;
        perpendicular.z += displacement.z;
        lenO = perpendicular.x * perpendicular.x + perpendicular.y * perpendicular.y +
               perpendicular.z * perpendicular.z;
        dist = gxMathFastSqrt(lenO);
        *tNear = -1.0e21f;
        *tFar = 1.0e21f;
        return dist <= radius;
    }

    invLen = 1.0f / invLen;
    n.x *= invLen;
    n.y *= invLen;
    n.z *= invLen;
    dist = displacement.x * n.x + displacement.y * n.y + displacement.z * n.z;
    if (dist < 0.0f) {
        dist = -dist;
    }
    hit = (dist <= radius);
    if (hit) {
        vector.x = displacement.y * cylAxis->z - displacement.z * cylAxis->y;
        vector.y = displacement.z * cylAxis->x - displacement.x * cylAxis->z;
        vector.z = displacement.x * cylAxis->y - displacement.y * cylAxis->x;
        tMid = -(vector.x * n.x + vector.y * n.y + vector.z * n.z);
        tMid = invLen * tMid;
        vector.x = n.y * cylAxis->z - n.z * cylAxis->y;
        vector.y = n.z * cylAxis->x - n.x * cylAxis->z;
        vector.z = n.x * cylAxis->y - n.y * cylAxis->x;
        lenQ = vector.x * vector.x + vector.y * vector.y + vector.z * vector.z;
        invQ = gxMathFastInvSqrt(lenQ);
        vector.y *= invQ;
        vector.x *= invQ;
        vector.z *= invQ;
        denom = dir->x * vector.x + dir->y * vector.y + dir->z * vector.z;
        halfChord = gxMathFastSqrt(radius * radius - dist * dist);
        chordOffset = halfChord / denom;
        if (chordOffset < 0.0f) {
            chordOffset = -chordOffset;
        }
        *tNear = tMid - chordOffset;
        *tFar = tMid + chordOffset;
    }
    return hit;
}

void parametric_ray_to_point(Vec* out, Vec* origin, Vec* dir, float t) {
    out->x = dir->x * t + origin->x;
    out->y = dir->y * t + origin->y;
    out->z = dir->z * t + origin->z;
}

static void fn_stub1(float* x) {
    x[0] = 0.5f;
    x[1] = 2.0f;
    x[2] = 1.0f;
    x[3] = 3.0f;
    x[4] = 0.001f;
}

int intersect_xz_lines(const Vec* p, float a, const Vec* dir, float b, Vec* out) {
    float px;
    float pz;
    float dx;
    float bx;
    float neg_dx;
    float dz;
    float bz;
    float neg_a;
    float cross;
    float t;

    px = p->x;
    pz = p->z;
    dx = dir->x;
    dz = dir->z;
    neg_a = -a;
    neg_dx = -dx;
    bx = dx * b;
    bz = dz * b;
    cross = px * dz + pz * neg_dx;
    if (cross == 0.0f) {
        return 0;
    }
    t = -(neg_a + (px * bx + pz * bz)) / cross;
    out->x = dz * t + bx;
    out->z = neg_dx * t + bz;
    out->y = 0.0f;
    return 1;
}
