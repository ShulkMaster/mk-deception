#ifndef CRI_ADX_STM_H
#define CRI_ADX_STM_H

#include "cri/adxt_internal.h"

typedef void (*ADXStreamEosCallback)(void* object);

#ifdef __cplusplus
extern "C" {
#endif

void ADXSTM_EntryEosFunc(
    ADXStream* stream, ADXStreamEosCallback callback, void* object);
s32 ADXSTM_GetNumSctIbuf(ADXStream* stream);
s32 ADXSTM_SetBufSize(ADXStream* stream, s32 minimum_size, s32 maximum_size);
void ADXSTM_ExecServer(void);
void ADXSTMF_ExecHndl(ADXStream* stream);
void adxstmf_stat_exec(ADXStream* stream);
void ADXSTM_SetEos(ADXStream* stream, s32 sector_count);
void ADXSTM_Stop(ADXStream* stream);
void ADXSTM_StopNw(ADXStream* stream);
s32 ADXSTM_Start(ADXStream* stream);
s32 ADXSTM_Tell(ADXStream* stream);
s32 ADXSTM_Seek(ADXStream* stream, s32 position);
s32 ADXSTM_GetStat(ADXStream* stream);
void ADXSTM_ReleaseFile(ADXStream* stream);
void ADXSTM_ReleaseFileNw(ADXStream* stream);
void ADXSTM_BindFileNw(
    ADXStream* stream, const char* filename, void* directory, s32 file_offset,
    s32 file_sectors);
void ADXSTM_Destroy(ADXStream* stream);
ADXStream* ADXSTM_Create(SJ* sj, s32 priority);
void ADXSTM_Finish(void);
s32 ADXSTM_Init(void);

#ifdef __cplusplus
}
#endif

#endif
