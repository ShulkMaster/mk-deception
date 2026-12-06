#ifndef CRI_ADX_CRS_H
#define CRI_ADX_CRS_H

#include "dolphin/types.h"

#ifdef __cplusplus
extern "C" {
#endif

void ADXCRS_Unlock(void);
void ADXCRS_Lock(void);
void ADXCRS_Init(void);

#ifdef __cplusplus
}
#endif

#endif
