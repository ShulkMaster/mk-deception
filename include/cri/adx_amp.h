#ifndef CRI_ADX_AMP_H
#define CRI_ADX_AMP_H

#include "cri/adxt_internal.h"

typedef struct ADX_AMP {
    s8 used;
    s8 stat;
    s8 maxnch;
    s8 reserved_03;
    SJ* sji[2];
    SJ* sjo[2];
    s32 total_exsmpl[2];
    s32 nch;
    s32 sfreq;
    f32 frm_len;
    f32 frm_prd;
    s32 frm_no;
} ADX_AMP;

typedef ADX_AMP* ADXAMP;

RETAIL_LAYOUT_CHECK(ADXAMPSizeCheck, sizeof(ADX_AMP) == 0x30);

#ifdef __cplusplus
extern "C" {
#endif

void ADXAMP_SetSfreq(ADXAMP amp, s32 sfreq);
void ADXAMP_Stop(ADXAMP amp);
void ADXAMP_Start(ADXAMP amp);
void ADXAMP_Destroy(ADXAMP amp);

#ifdef __cplusplus
}
#endif

#endif
