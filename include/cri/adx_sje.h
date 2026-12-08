#ifndef CRI_ADX_SJE_H
#define CRI_ADX_SJE_H

#include "cri/sj.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct AdxSjeHandle AdxSjeHandle;

AdxSjeHandle* ADXSJE_Create(s32 input_count, SJ** input, SJ* output);
void ADXSJE_Destroy(AdxSjeHandle* encoder);
void ADXSJE_SetConfigSfa(AdxSjeHandle* encoder, s32 channels, s32 sample_rate,
                         s32 sample_count);
void ADXSJE_Start(AdxSjeHandle* encoder);
void ADXSJE_Stop(AdxSjeHandle* encoder);
void ADXSJE_ExecServer(void);
void ADXSJE_Finish(void);
void ADXSJE_Init(void);
s32 adxsje_write68(void* source, s32 element_size, s32 count, SJ* output);

#ifdef __cplusplus
}
#endif

#endif
