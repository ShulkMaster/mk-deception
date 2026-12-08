#ifndef CRI_ADX_ERRS_H
#define CRI_ADX_ERRS_H

#include "dolphin/types.h"

#ifdef __cplusplus
extern "C" {
#endif

void ADXERR_ItoA(s32 value, signed char* string, s32 length);
void ADXERR_ItoA2(s32 value1, s32 value2, signed char* string, s32 length);
void ADXERR_CallErrFunc2(const char* message1, const char* message2);
void ADXERR_CallErrFunc1(const char* message);
void ADXERR_Finish(void);
void ADXERR_Init(void);

#ifdef __cplusplus
}
#endif

#endif
