#ifndef CRI_ADX_SJE_H
#define CRI_ADX_SJE_H

#include "cri/sj.h"

#ifdef __cplusplus
extern "C" {
#endif

void ADXSJE_ExecServer(void);
void ADXSJE_Finish(void);
void ADXSJE_Init(void);
s32 adxsje_write68(void* source, s32 element_size, s32 count, SJ* output);

#ifdef __cplusplus
}
#endif

#endif
