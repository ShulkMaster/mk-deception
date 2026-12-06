#ifndef CRI_ADX_SUGC_H
#define CRI_ADX_SUGC_H

#include "dolphin/types.h"
typedef struct ADXTHandle ADXTHandle;

typedef struct ADXGC_DVDFS_PRM {
    int read_mode;
} ADXGC_DVDFS_PRM;

RETAIL_LAYOUT_CHECK(ADXGC_DVDFS_PRMSizeCheck, sizeof(ADXGC_DVDFS_PRM) == 4);

#ifdef __cplusplus
extern "C" {
#endif

void ADXGC_SetupDvdFs(const ADXGC_DVDFS_PRM* parameters);

void ADXGC_SetAdjsfreqFlg(ADXTHandle* handle, int enabled);
void adxgc_err_dvd(void* object, const char* message, void* handle);

#ifdef __cplusplus
}
#endif

#endif
