#ifndef MKD_SOFDEC_MPV_ERROR_H
#define MKD_SOFDEC_MPV_ERROR_H

#include "dolphin/types.h"

typedef struct MPVContext MPVContext;
typedef void (*MPVErrorCallback)(void* object, int error);

typedef struct MPVErrorInfo {
    MPVErrorCallback callback;
    void* callback_object;
    int first_error;
    int decoded_dct_count;
    int skipped_dct_count;
} MPVErrorInfo;

int MPVERR_SetCode(MPVContext* handle, int error);
int MPV_SetErrFunc(MPVContext* handle, MPVErrorCallback callback, void* object);
void MPVERR_InitErrInf(MPVErrorInfo* info);
void MPVERR_Init(void);

RETAIL_LAYOUT_CHECK(MPVErrorInfoSizeCheck, sizeof(MPVErrorInfo) == 0x14);

#endif
