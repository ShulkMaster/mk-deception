#ifndef MKD_SOFDEC_SFD_ERROR_H
#define MKD_SOFDEC_SFD_ERROR_H

#include "dolphin/types.h"
#include "sofdec/sfd_player_types.h"
typedef void (*SfdErrorCallback)(SfdCallbackObject object, int error);

typedef struct SfdErrorInfo {
    SfdErrorCallback callback;
    SfdCallbackObject callback_object;
    int first_error;
    int decoded_dct_count;
    int skipped_dct_count;
} SfdErrorInfo;

RETAIL_LAYOUT_CHECK(SfdErrorInfoSizeCheck, sizeof(SfdErrorInfo) == 0x14);

void SFLIB_InitErrInf(SfdErrorInfo* info);
int SFLIB_CheckHn(SfdHandle* handle);
int SFLIB_SetErr(SfdHandle* handle, int error);
int SFD_SetErrFn(SfdHandle* handle, SfdErrorCallback callback,
                 SfdCallbackObject object);
void SFLIB_LockCs(int* token);
void SFLIB_UnlockCs(int* token);

#endif
