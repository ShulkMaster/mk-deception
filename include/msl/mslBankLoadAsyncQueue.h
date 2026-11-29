#ifndef MSL_BANK_LOAD_ASYNC_QUEUE_H
#define MSL_BANK_LOAD_ASYNC_QUEUE_H

#include "dolphin/types.h"

typedef struct _mslSystem _mslSystem;

typedef struct _mslAsyncResponse _mslAsyncResponse;

struct _mslAsyncResponse {
    void (*callback)(_mslAsyncResponse*);
    int status;
    void* result;
};

RETAIL_LAYOUT_CHECK(MslAsyncResponseSizeCheck, sizeof(_mslAsyncResponse) == 0xC);

#ifdef __cplusplus
void mslAsyncBegin(_mslAsyncResponse* response, void* user_data);
void mslAsyncComplete(_mslAsyncResponse* response, bool succeeded,
                      void* result, void* error);
#endif

#ifdef __cplusplus
extern "C" {
#endif

int mslBankLoadAsyncCancelNamed(char* filename);

void mslBankLoadAsync(
    _mslSystem* system, u32 flags, char* filename,
    _mslAsyncResponse* response);

#ifdef __cplusplus
}
#endif

#endif
