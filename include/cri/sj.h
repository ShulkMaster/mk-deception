#ifndef CRI_SJ_H
#define CRI_SJ_H

#include "dolphin/types.h"

typedef struct SJCK {
    unsigned char* data;
    s32 len;
} SJCK;

void SJRBF_Init(void);
void SJRBF_Finish(void);

typedef struct SJUuid {
    u32 time_low;
    u16 time_mid;
    u16 time_high_and_version;
    u8 clock_sequence_and_node[8];
} SJUuid;

typedef struct SJ SJ;
typedef struct SJInterface SJInterface;
typedef void (*SJErrorCallback)(void* object, int error);

struct SJInterface {
    void* reserved[3];
    void (*destroy)(SJ* sj);
    const void* (*get_uuid)(SJ* sj);
    void (*reset)(SJ* sj);
    void (*get_chunk)(SJ* sj, s32 channel, s32 max_size, SJCK* chunk);
    void (*unget_chunk)(SJ* sj, int channel, SJCK* chunk);
    void (*put_chunk)(SJ* sj, int channel, SJCK* chunk);
    int (*get_num_data)(SJ* sj, int channel);
    int (*is_get_chunk)(SJ* sj, int channel, int size, int* available);
    void (*entry_error_func)(SJ* sj, SJErrorCallback callback, void* object);
};

struct SJ {
    const SJInterface* interface;
};

RETAIL_LAYOUT_CHECK(SJChunkSizeCheck, sizeof(SJCK) == 0x08);
RETAIL_LAYOUT_CHECK(SJUuidSizeCheck, sizeof(SJUuid) == 0x10);
RETAIL_LAYOUT_CHECK(SJInterfaceSizeCheck, sizeof(SJInterface) == 0x30);

SJ* SJRBF_Create(void* buffer, int buffer_size, int extra_size);
int SJRBF_GetFlowCnt(SJ* sj, int channel, int counter);
SJ* SJMEM_Create(void* buffer, int buffer_size);
int SJMEM_GetBufSize(SJ* sj);

unsigned char* SJ_SearchTag(
    SJCK* source, const char* tag, const char* terminator, SJCK* result);
void SJ_SplitChunk(const SJCK* source, s32 nbyte, SJCK* first, SJCK* remainder);

int SJRBF_GetXtrSize(SJ* sj);
int SJRBF_GetBufSize(SJ* sj);
u8* SJRBF_GetBufPtr(SJ* sj);
int SJRBF_IsGetChunk(SJ* sj, int channel, int size, int* available);
void SJRBF_UngetChunk(SJ* sj, int channel, SJCK* chunk);
void SJRBF_PutChunk(SJ* sj, int channel, SJCK* chunk);
void SJRBF_GetChunk(SJ* sj, s32 channel, s32 max_size, SJCK* chunk);
int SJRBF_GetNumData(SJ* sj, int channel);
void SJRBF_Reset(SJ* sj);
void SJRBF_EntryErrFunc(SJ* sj, SJErrorCallback callback, void* object);
const void* SJRBF_GetUuid(SJ* sj);
void SJRBF_Destroy(SJ* sj);
void SJRBF_Error(void* object, int error);
int SJMEM_IsGetChunk(SJ* sj, int channel, int size, int* available);
void SJMEM_UngetChunk(SJ* sj, int channel, SJCK* chunk);
void SJMEM_PutChunk(SJ* sj, int channel, SJCK* chunk);
void SJMEM_GetChunk(SJ* sj, s32 channel, s32 max_size, SJCK* chunk);
int SJMEM_GetNumData(SJ* sj, int channel);
void SJMEM_Reset(SJ* sj);
void SJMEM_EntryErrFunc(SJ* sj, SJErrorCallback callback, void* object);
const void* SJMEM_GetUuid(SJ* sj);
void SJMEM_Destroy(SJ* sj);
void SJMEM_Finish(void);
void SJMEM_Init(void);
void SJMEM_Error(void* object, int error);
void SJUNI_Finish(void);
void SJUNI_Init(void);
void SJCRS_Unlock(void);
void SJCRS_Lock(void);
void SJERR_CallErr(const char* message);

#endif
