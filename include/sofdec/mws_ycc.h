#ifndef MKD_SOFDEC_MWS_YCC_H
#define MKD_SOFDEC_MWS_YCC_H

#include "dolphin/types.h"

typedef struct MwsYccPlane {
    void* y;
    void* cb;
    void* cr;
    int y_pitch;
    int cb_pitch;
    int cr_pitch;
} MwsYccPlane;

RETAIL_LAYOUT_CHECK(MwsYccPlaneSizeCheck, sizeof(MwsYccPlane) == 0x18);

void mwPlyCalcYccPlane(void* buffer, int width, int height, MwsYccPlane* output);

#endif
