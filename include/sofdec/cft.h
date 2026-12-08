#ifndef SOFDEC_CFT_H
#define SOFDEC_CFT_H

#include "dolphin/types.h"

typedef struct CFTYcc420Planar {
    const u8* y;
    const u8* cb;
    const u8* cr;
    s32 y_stride;
    s32 cb_stride;
    s32 cr_stride;
} CFTYcc420Planar;

typedef struct CFTArgb8888Output {
    u8* data;
    s32 width;
    s32 height;
    s32 stride;
} CFTArgb8888Output;

typedef float CFTArgbTable[3][256][4];
typedef float CFTMtx3D[3][3];
typedef unsigned char CFTConvTable[256];
RETAIL_LAYOUT_CHECK(CFTYcc420PlanarSizeCheck, sizeof(CFTYcc420Planar) == 0x18);
RETAIL_LAYOUT_CHECK(CFTArgb8888OutputSizeCheck, sizeof(CFTArgb8888Output) == 0x10);

void CFT_MakeMtx3D(CFTMtx3D left, CFTMtx3D right, CFTMtx3D product);
void CFT_MakeInverseMtx3D(CFTMtx3D matrix, CFTMtx3D inverse);
void CFT_MakeInvConvTableCustom(CFTConvTable luma, CFTConvTable chroma_u,
                                CFTConvTable chroma_v);
void CFT_MakeArgb8888ColAdjTbl(void* table);
void CFT_MakeYcc422ColAdjTbl(void* table);

void CFT_MakeArgb8888Alp3211Tbl(CFTArgbTable table, u8 alpha0, u8 alpha1, u8 alpha2);
void CFT_MakeArgb8888Alp3110Tbl(CFTArgbTable table, u8 alpha0, u8 alpha1, u8 alpha2);
void CFT_MakeArgb8888AlpLumiTbl(s32 reverse, s32 low, s32 high, CFTArgbTable table);
void CFT_Ycc420plnToArgb8888Init(void);

#endif
