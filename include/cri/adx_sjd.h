#ifndef CRI_ADX_SJD_H
#define CRI_ADX_SJD_H

#include "cri/adxt_internal.h"

typedef void (*AdxSjdTrapCallback)(void* object);

#ifdef __cplusplus
extern "C" {
#endif

void ADXSJD_EntryTrapFunc(
    AdxSjdHandle* handle, AdxSjdTrapCallback callback, void* object);
void ADXSJD_RestoreSnapshot(AdxSjdHandle* handle);
void ADXSJD_TakeSnapshot(AdxSjdHandle* handle);
u8* ADXSJD_GetSpsdInfo(AdxSjdHandle* handle);
s16 ADXSJD_GetDefPan(AdxSjdHandle* handle, s32 channel);
s16 ADXSJD_GetDefOutVol(AdxSjdHandle* handle);
s32 ADXSJD_GetLpEndOfst(AdxSjdHandle* handle);
s32 ADXSJD_GetLpEndPos(AdxSjdHandle* handle);
s32 ADXSJD_GetLpStartOfst(AdxSjdHandle* handle);
s32 ADXSJD_GetLpStartPos(AdxSjdHandle* handle);
s32 ADXSJD_GetNumLoop(AdxSjdHandle* handle);
s32 ADXSJD_GetTotalNumSmpl(AdxSjdHandle* handle);
s32 ADXSJD_GetBlkSmpl(AdxSjdHandle* handle);
s32 ADXSJD_GetOutBps(AdxSjdHandle* handle);
s32 ADXSJD_GetNumChan(AdxSjdHandle* handle);
s32 ADXSJD_GetSfreq(AdxSjdHandle* handle);
s32 ADXSJD_GetFormat(AdxSjdHandle* handle);
s32 ADXSJD_GetFmtBps(AdxSjdHandle* handle);
s32 ADXSJD_GetHdrLen(AdxSjdHandle* handle);
void ADXSJD_SetTrapDtLen(AdxSjdHandle* handle, s32 length);
void ADXSJD_SetTrapCnt(AdxSjdHandle* handle, s32 count);
void ADXSJD_SetTrapNumSmpl(AdxSjdHandle* handle, s32 samples);
void ADXSJD_SetLnkSw(AdxSjdHandle* handle, s32 link_switch);
void ADXSJD_SetKeyString(AdxSjdHandle* handle, const char* key);
void ADXSJD_SetDecPos(AdxSjdHandle* handle, s32 position);
s32 ADXSJD_GetDecNumSmpl(AdxSjdHandle* handle);
s32 ADXSJD_GetDecDtLen(AdxSjdHandle* handle);
void ADXSJD_ExecServer(void);
void ADXSJD_ExecHndl(AdxSjdHandle* handle);
short* adxsjd_get_wr(void* object, s32* write_position, s32* writable_samples, s32* limit_samples);
void adxsjd_decode_prep(AdxSjdHandle* handle);
void ADXSJD_Stop(AdxSjdHandle* handle);
void ADXSJD_Start(AdxSjdHandle* handle);
void ADXSJD_TermSupply(AdxSjdHandle* handle);
void ADXSJD_SetMaxDecSmpl(AdxSjdHandle* handle, s32 samples);
void ADXSJD_SetInSj(AdxSjdHandle* handle, SJ* input);
s32 ADXSJD_GetStat(AdxSjdHandle* handle);
void ADXSJD_Destroy(AdxSjdHandle* handle);
AdxSjdHandle* ADXSJD_Create(SJ* input, s32 channel_count, SJ** output);
void ADXSJD_Finish(void);
void ADXSJD_Init(void);

#ifdef __cplusplus
}
#endif

#endif
