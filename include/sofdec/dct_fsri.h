#ifndef MKD_SOFDEC_DCT_FSRI_H
#define MKD_SOFDEC_DCT_FSRI_H

#include "dolphin/types.h"

typedef struct DctFsriBlock {
    s16 samples[64];
} DctFsriBlock;

typedef struct DctFsriParams {
    s8 block_nonzero[6];
    u8 field_06[0x12];
    s32 decoded;
    s32 skipped;
    u8 field_20[8];
    int coded_block_pattern;
    float* coefficients;
    DctFsriBlock** output_blocks;
    u8 field_34[0x14];
    float* workspace;
    u8 field_4C[8];
} DctFsriParams;

void DCT_FsriInitPa(DctFsriParams* params);
void DCT_FsriInit(void);
void DCT_FsriInitScaleTbl(float scale_table[64]);

RETAIL_LAYOUT_CHECK(DctFsriBlockSizeCheck, sizeof(DctFsriBlock) == 0x80);
RETAIL_LAYOUT_CHECK(DctFsriParamsSizeCheck, sizeof(DctFsriParams) == 0x54);

extern void DCT_FsriTransCbp(DctFsriParams* params);
extern void DCT_FsriSetGqr(void);
extern void DCT_FsriTrans6Blk(DctFsriParams* params);
extern void DCT_FsriInitScanTbl(const signed char source[64], signed char destination[64]);

void DCT_AcIdctDouble(const double input[64], double output[64]);
void DCT_AcInit(void);
const char* DCT_GetVerStr(void);
#endif
