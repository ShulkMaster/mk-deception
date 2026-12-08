#include "math/gxMat.h"

RETAIL_LAYOUT_CHECK(Mat33SizeMustBe0x30, (sizeof(Mat33) == 0x30));

void gxMat33Tx31(Vec* out, Vec* v, Mat33* m) {
    out->x = v->x * m->col0.x + v->y * m->col1.x + v->z * m->col2.x;
    out->y = v->x * m->col0.y + v->y * m->col1.y + v->z * m->col2.y;
    out->z = v->x * m->col0.z + v->y * m->col1.z + v->z * m->col2.z;
}

void gxMatScaledByV3(Mat33* out, Mat33* in, Vec* scale) {
    PSVECScale(&in->col0, &out->col0, scale->x);
    PSVECScale(&in->col1, &out->col1, scale->y);
    PSVECScale(&in->col2, &out->col2, scale->z);
    out->flags &= ~1;
}

void gxMat33x33_Check(Mat33* out, const Mat33* a, const Mat33* b) {
    gxMat33x33(out, a, b);
}

void gxMatV3MatAddV3_Check(Vec* out, Vec* v, Mat33* m, Vec* add) {
    out->x = add->x + (v->x * m->col0.x + v->y * m->col1.x + v->z * m->col2.x);
    out->y = add->y + (v->x * m->col0.y + v->y * m->col1.y + v->z * m->col2.y);
    out->z = add->z + (v->x * m->col0.z + v->y * m->col1.z + v->z * m->col2.z);
}

void gxMatV3MatAddV3(Vec* out, Vec* v, Mat33* m, Vec* add) {
    out->x = add->x + (v->x * m->col0.x + v->y * m->col1.x + v->z * m->col2.x);
    out->y = add->y + (v->x * m->col0.y + v->y * m->col1.y + v->z * m->col2.y);
    out->z = add->z + (v->x * m->col0.z + v->y * m->col1.z + v->z * m->col2.z);
}

void gxMat33x33(Mat33* out, const Mat33* a, const Mat33* b) {
    if (out == a || out == b) {
        float c[3][3];

        c[0][0] = a->col0.x * b->col0.x + a->col0.y * b->col1.x +
                  a->col0.z * b->col2.x;
        c[0][1] = a->col0.x * b->col0.y + a->col0.y * b->col1.y +
                  a->col0.z * b->col2.y;
        c[0][2] = a->col0.x * b->col0.z + a->col0.y * b->col1.z +
                  a->col0.z * b->col2.z;
        c[1][0] = a->col1.x * b->col0.x + a->col1.y * b->col1.x +
                  a->col1.z * b->col2.x;
        c[1][1] = a->col1.x * b->col0.y + a->col1.y * b->col1.y +
                  a->col1.z * b->col2.y;
        c[1][2] = a->col1.x * b->col0.z + a->col1.y * b->col1.z +
                  a->col1.z * b->col2.z;
        c[2][0] = a->col2.x * b->col0.x + a->col2.y * b->col1.x +
                  a->col2.z * b->col2.x;
        c[2][1] = a->col2.x * b->col0.y + a->col2.y * b->col1.y +
                  a->col2.z * b->col2.y;
        c[2][2] = a->col2.x * b->col0.z + a->col2.y * b->col1.z +
                  a->col2.z * b->col2.z;
        out->col0.x = c[0][0];
        out->col0.y = c[0][1];
        out->col0.z = c[0][2];
        out->col1.x = c[1][0];
        out->col1.y = c[1][1];
        out->col1.z = c[1][2];
        out->col2.x = c[2][0];
        out->col2.y = c[2][1];
        out->col2.z = c[2][2];
    } else {
        out->col0.x = a->col0.x * b->col0.x + a->col0.y * b->col1.x +
                       a->col0.z * b->col2.x;
        out->col0.y = a->col0.x * b->col0.y + a->col0.y * b->col1.y +
                       a->col0.z * b->col2.y;
        out->col0.z = a->col0.x * b->col0.z + a->col0.y * b->col1.z +
                       a->col0.z * b->col2.z;
        out->col1.x = a->col1.x * b->col0.x + a->col1.y * b->col1.x +
                       a->col1.z * b->col2.x;
        out->col1.y = a->col1.x * b->col0.y + a->col1.y * b->col1.y +
                       a->col1.z * b->col2.y;
        out->col1.z = a->col1.x * b->col0.z + a->col1.y * b->col1.z +
                       a->col1.z * b->col2.z;
        out->col2.x = a->col2.x * b->col0.x + a->col2.y * b->col1.x +
                       a->col2.z * b->col2.x;
        out->col2.y = a->col2.x * b->col0.y + a->col2.y * b->col1.y +
                       a->col2.z * b->col2.y;
        out->col2.z = a->col2.x * b->col0.z + a->col2.y * b->col1.z +
                       a->col2.z * b->col2.z;
        out->flags = a->flags & b->flags;
    }
}
